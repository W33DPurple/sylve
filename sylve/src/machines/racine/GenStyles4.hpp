#pragma once
// RACINE — the fourth page of GEN's styles (2026-11-18, lot SONS4, textures):
// AMAPIANO first (the log drum's lines: syncopated, short, the long glides),
// and the genres around it that the 24 styles did not reach. Each style is a
// row of data (its figure, how it picks its notes, its kick, its slides, its
// colour, the families GEN SOUND draws for it), read by Generator.hpp,
// Mutate.hpp, GenSound.hpp and PushRacine.hpp (included inside namespace
// racine by Generator.hpp, after the enum of the styles).
//
// (At the merge: lot `percussions` writes AFRO / AMAPIANO for FORET's GEN; the
// two sit together, nothing shared.)

namespace genfig4 {

/// One style of the fourth page.
struct Style4 {
	float fig[2][16];   // the weight of each sixteenth, two figures (the seed picks)
	float rootBias;     // how often a note is the bar's root
	float octave;       // the chance of an octave up (scaled by RANGE as the others)
	bool octOffbeat;    // the octave only on the off-beat eighths
	int heldMax;        // a note may hold up to this many steps more (0: short notes)
	float holdChance;   // ... this often
	float ghost;        // a weak sixteenth played soft this often
	float ratchet;      // a burst (32nds) this often
	float awOn, awOff;  // accent weight on the beat / elsewhere
	float sw;           // slide weight of a note
	bool prog;          // the root may move along the phrase
	bool approach;      // the note before the bar line approaches it
	int autoKick;       // KICK at AUTO: 0 FREE, 1 AVOID, 2 WITH (GenKick order mapped by Generator)
	float onKick;       // WITH: the chance of a note on a kick after the first
	float slideW;       // GEN's slide weight of the style (Mutate.hpp)
};

// AMAPIANO: the log drum. Nothing on the one (the kick has it), the line falls
// on the "e" and the "a", short notes, some held into the long glides.
// AFROHOUSE: a rolling syncopated bass, the root weighed, like a tom.
// GQOM: dark, broken, 3-3-2, a few held notes, low.
// BOUNCE: the donk of scouse house and hard bounce: the off-beat, the octave.
// UKFUNKY: syncopated, percussive, the tribal swing of UK funky.
// BAILE: funk carioca, the tamborzao (3-3-4-3-3), short.
// JERSEY: Jersey club, the bouncing triplet-feel kicks, bass on the gaps.
// KWAITO: slowed house, held notes on the off-beat, round.
constexpr Style4 kStyles[8] = {
	{{{0.04f, 0.1f, 0.15f, 0.75f, 0.05f, 0.1f, 0.7f, 0.15f, 0.1f, 0.05f, 0.8f, 0.55f, 0.05f, 0.1f, 0.7f, 0.25f},
	  {0.04f, 0.05f, 0.6f, 0.2f, 0.05f, 0.1f, 0.75f, 0.05f, 0.1f, 0.6f, 0.15f, 0.7f, 0.05f, 0.1f, 0.4f, 0.6f}},
	 0.45f, 0.3f, false, 2, 0.45f, 0.15f, 0.f, 0.5f, 0.8f, 0.9f, true, false, 1, 0.3f, 0.9f},
	{{{0.9f, 0.05f, 0.1f, 0.7f, 0.05f, 0.1f, 0.6f, 0.05f, 0.4f, 0.05f, 0.1f, 0.7f, 0.05f, 0.1f, 0.6f, 0.2f},
	  {0.9f, 0.05f, 0.5f, 0.1f, 0.05f, 0.6f, 0.1f, 0.4f, 0.1f, 0.05f, 0.6f, 0.1f, 0.5f, 0.05f, 0.6f, 0.1f}},
	 0.65f, 0.1f, false, 1, 0.2f, 0.2f, 0.f, 0.5f, 0.6f, 0.35f, true, true, 0, 0.7f, 0.35f},
	{{{1.f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.5f, 0.03f, 0.03f},
	  {0.9f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f}},
	 0.7f, 0.05f, false, 2, 0.4f, 0.f, 0.1f, 0.8f, 0.5f, 0.3f, false, true, 2, 0.6f, 0.3f},
	{{{0.04f, 0.04f, 1.f, 0.04f, 0.04f, 0.04f, 1.f, 0.04f, 0.04f, 0.04f, 1.f, 0.04f, 0.04f, 0.04f, 1.f, 0.04f},
	  {0.04f, 0.04f, 1.f, 0.3f, 0.04f, 0.04f, 1.f, 0.04f, 0.04f, 0.04f, 1.f, 0.3f, 0.04f, 0.04f, 1.f, 0.2f}},
	 0.8f, 0.35f, true, 0, 0.f, 0.f, 0.f, 0.9f, 0.3f, 0.1f, true, false, 1, 0.2f, 0.1f},
	{{{0.9f, 0.05f, 0.05f, 0.6f, 0.05f, 0.05f, 0.5f, 0.05f, 0.05f, 0.7f, 0.05f, 0.05f, 0.6f, 0.05f, 0.4f, 0.05f},
	  {0.8f, 0.05f, 0.4f, 0.05f, 0.05f, 0.7f, 0.05f, 0.05f, 0.6f, 0.05f, 0.05f, 0.6f, 0.05f, 0.3f, 0.05f, 0.5f}},
	 0.5f, 0.15f, false, 0, 0.f, 0.25f, 0.f, 0.5f, 0.8f, 0.3f, true, true, 0, 0.7f, 0.3f},
	{{{1.f, 0.03f, 0.03f, 0.85f, 0.03f, 0.03f, 0.85f, 0.03f, 0.03f, 0.03f, 0.85f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f},
	  {1.f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f, 0.8f, 0.03f, 0.03f, 0.03f, 0.8f, 0.3f}},
	 0.7f, 0.2f, false, 0, 0.f, 0.f, 0.1f, 0.9f, 0.6f, 0.2f, false, false, 2, 0.8f, 0.2f},
	{{{0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.03f, 0.7f, 0.03f, 0.6f, 0.03f, 0.6f, 0.03f},
	  {0.9f, 0.03f, 0.03f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.7f, 0.03f, 0.03f, 0.6f, 0.03f, 0.03f, 0.7f, 0.03f}},
	 0.6f, 0.2f, false, 0, 0.f, 0.f, 0.15f, 0.6f, 0.6f, 0.4f, true, false, 0, 0.6f, 0.4f},
	{{{0.3f, 0.03f, 0.9f, 0.03f, 0.1f, 0.03f, 0.9f, 0.03f, 0.3f, 0.03f, 0.9f, 0.03f, 0.1f, 0.03f, 0.9f, 0.2f},
	  {0.6f, 0.03f, 0.8f, 0.03f, 0.03f, 0.3f, 0.8f, 0.03f, 0.2f, 0.03f, 0.8f, 0.03f, 0.03f, 0.3f, 0.8f, 0.03f}},
	 0.6f, 0.1f, true, 2, 0.5f, 0.f, 0.f, 0.4f, 0.8f, 0.3f, true, true, 1, 0.4f, 0.3f},
};
constexpr const char* kNames[8] = {"AMAPIANO", "AFROHOUS", "GQOM", "BOUNCE", "UKFUNKY", "BAILE", "JERSEY", "KWAITO"};
constexpr const char* kWhat[8] = {
	"amapiano: the log drum, syncopated, short notes and long glides",
	"afro house: rolling and syncopated, the root like a tom",
	"gqom: dark and broken, 3-3-2, a few held notes",
	"bounce: the donk on the off-beat, the octave (scouse, hard bounce)",
	"UK funky: syncopated and percussive, the tribal swing",
	"baile funk: the tamborzao, 3-3-4-3-3, short",
	"Jersey club: the bounce of its kicks, the bass in the gaps",
	"kwaito: slowed house, round notes held on the off-beat",
};

}  // namespace genfig4
