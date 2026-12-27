#pragma once
// CANOPÉE — the common browser: every factory sound of every hosted machine,
// tagged by category, and CANOPÉE's own sounds.
//
// The machines' tables are not touched: a sound of the list is (engine, its
// place in its instrument's own Browse list), and loading it calls that
// instrument's own recall (Host::loadPreset), so the params land where they
// land on the instrument. What this file adds is the category of each, judged
// from its name (most replicas name their sounds: "Slow strings", "Sync lead")
// or, for the two that do not (the sixteen sounds of the Juno-106, the
// programs of the Polysix), from their panels: attack, sustain, release,
// register, resonance, the chorus or the ensemble.
//
// The list is sorted by category, then by machine, then in each machine's own
// order: the Browse button pages through it as it is (a page holds one
// category of one machine at most), and the Browse mode of CANOPÉE steps
// through it with an encoder by category, one by machine, one by sound.
#include "Hosts.hpp"

namespace canopee {

enum Category { CAT_PAD, CAT_STRINGS, CAT_LEAD, CAT_BASS, CAT_KEYS, CAT_PLUCK, CAT_BELL, CAT_BRASS, CAT_TEXTURE, CAT_FX, CAT_COUNT };
constexpr const char* kCategoryNames[CAT_COUNT] = {"PAD", "STRINGS", "LEAD", "BASS", "KEYS", "PLUCK", "BELL", "BRASS", "TEXTURE", "FX"};
constexpr push::PushColor kCategoryHues[CAT_COUNT] = {
	push::PushColor::Spring, push::PushColor::Turquoise, push::PushColor::Red, push::PushColor::Blue, push::PushColor::Amber,
	push::PushColor::Yellow, push::PushColor::Sky, push::PushColor::Orange, push::PushColor::Orchid, push::PushColor::Magenta,
};

constexpr int kMaxFactory = 32;  // sounds of one machine at most (the Polysix's 32 programs)
struct FactoryTags {
	int count;                 // as the instrument's Browse list has them
	int8_t cat[kMaxFactory];
};

#define P CAT_PAD
#define ST CAT_STRINGS
#define L CAT_LEAD
#define B CAT_BASS
#define K CAT_KEYS
#define PL CAT_PLUCK
#define BE CAT_BELL
#define BR CAT_BRASS
#define T CAT_TEXTURE
#define F CAT_FX
constexpr FactoryTags kFactoryTags[E_COUNT] = {
	// Juno-106, A11-A28 (judged from the panels: no names).
	{16, {K, ST, P, B, K, PL, K, T, PL, L, L, ST, B, F, F, BR}},
	// Prophet-5: Roll Saw, Roll Sqr, DeepBass, Strings, PWM Pad, DriftPad, Hollow, Brass, PM Bell, SyncLead, Insects.
	{11, {B, B, B, ST, P, P, P, BR, BE, L, T}},
	// Jupiter-8: RollBas1, RollBas2, DeepBass, Warm Pad, ThinStrg, PWM Pad, SweepPad, Brass, XModBell, SyncLead, Arpeggio.
	{11, {B, B, B, P, ST, P, P, BR, BE, L, PL}},
	// PPG Wave 2.2: slow sweep pad, glass drift pad, phase strings, choir mist pad, glass bell, vocal texture,
	// digital organ, harsh alien lead, rolling basses, deep long bass, wild lottery.
	{12, {P, P, ST, P, BE, T, K, L, B, B, B, F}},
	// DX7: three rolling basses, deep long, sub sine, frog, hollow log, moss bell, cricket, dawn pad, laser zap, saw lead.
	{12, {B, B, B, B, B, F, PL, BE, F, P, F, L}},
	// Polysix, A1-D8 (judged from the panels: no names). (lot 0812B couleur) C1-D8 sounds of
	// their own (they were A1-B8 again): dub chord, minimal stab, psychill pad, rolling bass,
	// forest pluck, dark texture, acid lead, ambient strings; dark stab, glass bell, deep pad,
	// hollow bass, PWM arpeggio, wah texture, bright sweep pad, riser.
	{32, {P, ST, P, B, K, PL, K, T, P, ST, PL, B, BR, P, T, BE, K, PL, P, B, PL, T, L, ST, BR, BE, P, B, PL, T, P, F}},
	// Solina ((v10, pass 2) none before): full strings, high violins, low strings, brass choir, soft horn, dry organ.
	{6, {ST, ST, ST, BR, BR, K}},
	// Virus B: four basses, sub sine, chill pad, acid lead, forest squelch, twin saw lead, sync lead, perc zap.
	{11, {B, B, B, B, B, P, L, T, L, L, F}},
	// JP-8000: super saw lead, super saw pad, feedback lead, sync lead, triangle mod bell, x-mod metal,
	// arp pluck, resonant bass 24, three basses.
	{11, {L, P, L, L, BE, F, PL, B, B, B, B}},
	// CZ-101: three rolling basses, deep hollow, deep sweep, glass bell, hollow organ, metal noise,
	// evolving pad, laser zap, saw lead.
	{11, {B, B, B, B, B, BE, K, F, P, F, L}},
	// PS-3100: resonator sweep pad, choir, strings, just pad, percussive organ, S/H texture, drone,
	// three basses, glass bells, bend brass.
	{12, {P, P, ST, P, K, T, T, B, B, B, BE, BR}},
	// Mono/Poly: five basses, sync lead, shimmer lead, metal bell, fifths, poly pluck, arpeggio, forest zap.
	{12, {B, B, B, B, B, L, L, BE, L, PL, PL, F}},
	// Nord Lead 2: five basses (the acid line among them), sync lead, unison lead, soft pad, PWM strings,
	// FM bell, arp pluck, noise sweep.
	{12, {B, B, B, B, B, L, L, P, ST, BE, PL, F}},
	// (2026-11-17, SONS2) Tine EP: classic, suitcase trem, bark stage, mellow ballad,
	// deep house, bell tine, dub skank, lo-fi driven.
	{8, {K, K, K, K, K, BE, PL, K}},
	// Reed EP: classic, trem, growl stage, soft, pluck, fuzz.
	// (2026-12-25) sticky reed, thumb tines.
	{8, {K, K, K, K, PL, K, K, PL}},
	// Tonewheel Organ: jazz 888, gospel full, ballad 838, house organ, dub bubble,
	// soft flute, rock drive, full swell.
	{8, {K, K, K, K, PL, P, L, P}},
	// Choir (SONS2 voix): Aah, Ooh, Eeh, Mmm, Vowel Morph, Whisper.
	// (2026-12-25) talk tube, vocal chops, one word.
	{9, {P, P, P, P, T, T, L, F, PL}},
	// (2026-11-17, SONS3) Chiptune: square lead, thin lead, tri bass, pulse bass, arp chord,
	// coin pluck, laser zap, lo-fi pad.
	{8, {L, L, B, B, K, PL, F, P}},
	// Hoover: hoover, hoover lead, stab, dark, pad, rave bass.
	{6, {L, L, BR, L, P, B}},
	// (SONS3) Bowed: solo violin, viola legato, cello solo, contrabass, section, pizzicato, ponticello, flautando.
	// (2026-12-25) glass armonica, glass bowls, singing saw, waterphone, daxophone, noise machine.
	// (moteurs 5) erhu.
	{15, {ST, ST, ST, B, ST, PL, T, P, P, BE, L, T, L, F, L}},
	// (SONS3) Winds: flute, breathy flute, clarinet, oboe, tenor sax, horn section, trumpet;
	// (lot 0312) duduk, shakuhachi (a breath held: a pad), bansuri.
	// (moteurs 5) ney, zurna.
	{12, {L, L, L, L, L, BR, BR, L, P, L, P, L}},
	// (2026-11-18, SONS4) Piano: grand, pop, felt, upright, honky tonk, house, lo-fi, prepared.
	{8, {K, K, K, K, K, K, K, T}},
	// Plucked strings: nylon, steel, twelve, clean, funk mute, harp, clavinet,
	// harpsichord, sitar, oud, koto, banjo.
	// (2026-12-25) hammer dulcimer, cimbalom.
	// (moteurs 5) kora, guzheng, pipa, shamisen, santur, bouzouki, mandolin, saz.
	{22, {PL, PL, PL, PL, PL, PL, K, K, PL, PL, PL, PL, PL, PL, PL, PL, PL, PL, PL, PL, PL, PL}},
	// Mallets: marimba, vibes, xylophone, glockenspiel, celesta, music box, toy
	// piano, tubular bells, church bell, gamelan, steel pan; (lot 0312) mbira.
	// (2026-12-25) log drum (it plays the bass line of its music), slit drum.
	{14, {PL, K, PL, BE, BE, BE, BE, BE, BE, BE, PL, PL, B, PL}},
	// (2026-11-19, réanalyse 3) Drones: harmonium, Indian harmonium, musette accordion, melodica,
	// shruti box, highland pipes, didgeridoo, throat song; (lot 0312) hurdy-gurdy, vielle trompette
	// (the dog's buzz: the brass of the free parties).
	// (2026-12-25) blues harp, cupped harp, street organ.
	{13, {K, K, K, L, P, L, T, T, L, BR, L, L, K}},
	// (2026-11-23, lot v2 moteurs) Vector: vector pad, glass choir, VS sweep, station
	// loop, drift strings, digital bell, vox morph, dark motion.
	{8, {P, P, T, T, ST, BE, P, T}},
	// Additive: spectral pad, K5 strings, hollow organ, glass bell, vowel choir, odd
	// clarinet, bright brass, shimmer drift.
	{8, {P, ST, K, BE, P, L, BR, T}},
	// Poly SEM: OB brass, four voice pad, notch strings, wide sweep, SEM pluck, BP
	// voices, unison lead, sync brass.
	{8, {BR, P, ST, P, PL, T, L, BR}},
	// CS-80: blade brass, Vangelis pad, sweep strings, brass stab, square choir, CS
	// bell, low horn, breath lead.
	{8, {BR, P, ST, BR, P, BE, BR, L}},
	// (v3 POLLEN) Grains: pollen choir, glass cloud, bell dust, stretch strings,
	// robot swarm, wind haze, metal tide, beat chop.
	{8, {P, P, BE, ST, T, T, T, F}},
	// (v3 SOURCE) VP-330: talk, vox choir, robot count, ooh pad, psy robot, whisper,
	// talk box, frozen ahh.
	{8, {L, P, F, P, L, T, L, P}},
	// Speak: speak spell, count toy, tekno voice, robot loop, acid talk, psy
	// whisper, giant, child.
	{8, {F, F, L, F, L, T, F, F}},
	// Harmonizer: robot choir, tekno chorus, shift fifths, slow harmony, hard tune, wide cloud.
	{6, {P, L, L, P, L, T}},
	// (lot 0312) Wave Terrain: terrain pad, chaos garden, saddle lead, round bass,
	// lissajous bell, dune pluck, peak drift, fold storm.
	{8, {P, T, L, B, BE, PL, P, T}},
	// (lot 1412) Onde: super saw, glass pad, acid lead, vowel pluck, dark stab,
	// vocal drift, bell field, growl bass.
	{8, {L, P, L, PL, K, P, BE, B}},
	// (lot 2412 moteurs) TX81Z: rave bass, dry keys, short bell, half organ, brass four,
	// house stab, glass pad, dark zap.
	{8, {B, K, BE, K, BR, PL, P, F}},
	// Farfisa: compact, garage boost, dark flutes, sour reeds, psyche drone, rave
	// organ, thin strings, all booster.
	{8, {K, K, K, L, T, PL, ST, L}},
	// (2026-12-25) Rarities: talking pad, yah keys, formant glass, laser strings, ring stab,
	// deep width, nova singing, nova struck, jenny oboe, space clav, val fantasy, pocket
	// siren, cheap organ, bit chimes.
	// (moteurs 5) vox humana, poly clav, omni strings, logan melody, rs sheen, stylus lead, photo
	// wah, disc organ, worn choir, ghost strum.
	{24, {P, K, BE, ST, PL, B, P, K, L, L, PL, F, K, BE, P, K, ST, ST, ST, L, B, K, T, T}},
	// (lot 2412 moteurs 3) Scanned: slow ring, live saw, struck, low coil, hand glass, swarm,
	// coil keys, breathing.
	{8, {P, L, PL, B, P, T, K, P}},
	// (2026-12-25, moteurs 4) Eighties: breath glass, ring dance, steel bow, house organ, house keys,
	// garage bass, gravel choir, metal growl, rain keys, fat memory, voice swarm, audio rate, station
	// beat, slow morph, step acid.
	// (moteurs 5) trident brass, one swell, omni harp, chord button, endless strum.
	// (lot 2612) tuned bass, loop howl, broken wire, falling in, scatter bell, loose organ.
	{26, {P, BE, ST, K, K, B, P, B, BE, BR, P, L, T, P, B, BR, P, PL, K, T, B, L, L, P, BE, K}},
	// (2026-12-25, moteurs 5) Digital: mega bass, blast lead, loop bell, mod strings, rave stab, demo arp,
	// poly rasp, latch lead, gravel pit, envelope bass, sync buzz, timer pad, hand held, rewriter, engine
	// bell, beeper, wire choir, xor growl, random walk, la legende, stair lead, shaped vowel, wrapped saw,
	// algorithm pad.
	{24, {B, L, BE, ST, PL, PL, B, L, T, B, L, P, K, P, BE, L, P, B, P, F, L, L, B, P}},
};
#undef P
#undef ST
#undef L
#undef B
#undef K
#undef PL
#undef BE
#undef BR
#undef T
#undef F

/// The CANOPÉE machine on the browser: its own sounds (Patches.hpp).
constexpr int kOwnMachine = E_COUNT;

struct LibraryItem {
	int8_t category;
	int8_t machine;  // an engine, or kOwnMachine
	int16_t index;   // in the machine's list (or the CANOPÉE patch)
};

/// The whole list, sorted. Built once (no allocation: fixed room).
struct Library {
	static constexpr int kRoom = 1024;  // (2026-12-25, moteurs 5) 470 sounds now, and 64 kept free
	static constexpr int factorySounds() {
		int n = 0;
		for (const FactoryTags& t : kFactoryTags)
			n += t.count;
		return n;
	}
	LibraryItem item[kRoom];
	int count = 0;

	/// `own`: CANOPÉE's sounds with their categories.
	void build(const int8_t* ownCategories, int ownCount) {
		static_assert(factorySounds() + 64 <= kRoom, "CANOPEE: the library has no room left for a new sound");
		count = 0;
		for (int c = 0; c < CAT_COUNT; c++) {
			for (int m = 0; m <= E_COUNT; m++) {
				if (m == kOwnMachine) {
					for (int i = 0; i < ownCount && count < kRoom; i++)
						if (ownCategories[i] == c)
							item[count++] = {static_cast<int8_t>(c), static_cast<int8_t>(m), static_cast<int16_t>(i)};
					continue;
				}
				const FactoryTags& t = kFactoryTags[m];
				for (int i = 0; i < t.count && count < kRoom; i++)
					if (t.cat[i] == c)
						item[count++] = {static_cast<int8_t>(c), static_cast<int8_t>(m), static_cast<int16_t>(i)};
			}
		}
	}
	/// The first item of a category (and of a machine in it, -1 = any).
	int first(int category, int machine = -1) const {
		for (int i = 0; i < count; i++)
			if (item[i].category == category && (machine < 0 || item[i].machine == machine))
				return i;
		return -1;
	}
	int find(int machine, int index) const {
		for (int i = 0; i < count; i++)
			if (item[i].machine == machine && item[i].index == index)
				return i;
		return -1;
	}
	/// The machines a category holds, in order (`out` has E_COUNT + 1 room).
	int machinesIn(int category, int* out) const {
		int n = 0;
		for (int m = 0; m <= E_COUNT; m++)
			for (int i = 0; i < count; i++)
				if (item[i].category == category && item[i].machine == m) {
					out[n++] = m;
					break;
				}
		return n;
	}
};

}  // namespace canopee
