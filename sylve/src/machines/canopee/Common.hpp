#pragma once
// CANOPÉE — the common page: eight encoders that mean the same on every engine.
//
//   1 Cutoff   2 Reso   3 Env Amt   4 Attack   5 Decay   6 Sustain   7 Release   8 LFO Rate
//
// Why these eight: a pad, a pluck and a lead are shaped first by the filter
// (where it opens, how it rings, how far its envelope takes it) and by the
// loudness envelope; the LFO rate is what makes a pad breathe. Each engine's
// table below names the REAL params each one writes (the ids of its
// instrument's Rack params, those of its Device pages), so turning the common
// Cutoff moves the native cutoff, and the native page shows it moved: there is
// no copy, no macro. Where an engine has a separate filter envelope, Attack,
// Decay, Sustain and Release move it together with the loudness one (the
// loudness envelope is the value shown). Where an engine has nothing of the
// kind the slot is empty and the display says `--`: a struck string has no
// filter to open.
//
// (lot 19) Attack, Decay, Sustain and Release are never `--`: the stage an
// engine lacks (a struck string has no attack, a drone no decay) is one of the
// volume envelope CANOPÉE adds to it (AddedEnv.hpp, Host::addEnv), at rest
// until it is turned.
//
// (lot 7) The CZ-101 (envelopes of eight steps, a DCW in place of a filter) and
// the brightness of the DX7 (its modulators) depend on the sound: LiveSlots.hpp.
// Their rows below have none() there, and commonMapped() says yes.
//
// A target may be `invert`ed: on the DX7 a higher EG rate is a faster stage,
// so more Attack turns the six RATE 1 down.
//
// The detune of a layer (the Layers page) is the engine's own master tune,
// where it has one: CANOPÉE has no pitch of its own.
#include "../../core/FmtValue.hpp"  // (corr surface) one way to write a value
#include "Hosts.hpp"
#include "LiveSlots.hpp"  // (lot 7) the slots that follow the sound (CZ-101, DX7), the enum CommonSlot

namespace canopee {

constexpr const char* kCommonLabels[C_COUNT] = {"Cutoff", "Reso", "Env Amt", "Attack", "Decay", "Sustain", "Release", "LFORate"};

constexpr int kMaxTargets = 6;
struct Target {
	int16_t param;
	bool invert;
};
struct Slot {
	int count;
	Target t[kMaxTargets];
};
struct CommonMap {
	Slot slot[C_COUNT];
	int detune;  // the engine's master tune, -1 = none
};

constexpr Slot none() { return Slot{0, {}}; }
/// (lot 19) A stage of the envelope CANOPÉE adds (EnvSetting).
constexpr Slot added(int k) { return Slot{1, {{static_cast<int16_t>(kEnvId + k), false}}}; }
constexpr Slot one(int a) { return Slot{1, {{static_cast<int16_t>(a), false}}}; }
constexpr Slot two(int a, int b) { return Slot{2, {{static_cast<int16_t>(a), false}, {static_cast<int16_t>(b), false}}}; }
/// The same stage of the six operators of the DX7 (`which`: fm7::OP_RATE + n or
/// fm7::OP_LEVEL + n).
constexpr Slot sixOps(int which, bool invert) {
	return Slot{6,
		{{static_cast<int16_t>(0 * fm7::OP_PARAMS + which), invert}, {static_cast<int16_t>(1 * fm7::OP_PARAMS + which), invert},
		 {static_cast<int16_t>(2 * fm7::OP_PARAMS + which), invert}, {static_cast<int16_t>(3 * fm7::OP_PARAMS + which), invert},
		 {static_cast<int16_t>(4 * fm7::OP_PARAMS + which), invert}, {static_cast<int16_t>(5 * fm7::OP_PARAMS + which), invert}}};
}

// The ids are those of each instrument's Rack params (see its Device pages in
// machines/<name>/Push<X>.hpp). tests/test_canopee.cpp checks every one against
// the name its own page gives it.
constexpr CommonMap kCommon[E_COUNT] = {
	// Juno-106: one envelope for the VCF and the VCA.
	{{one(6), one(7), one(8), one(12), one(13), one(14), one(15), one(0)}, pushjuno::device::kTune},
	// Prophet-5: AMPLIFIER envelope, then FILTER envelope.
	{{one(16), one(17), one(18), two(24, 20), two(25, 21), two(26, 22), two(27, 23), one(32)}, 49},
	// Jupiter-8: ENV-2 (the VCA's), then ENV-1.
	{{one(16), one(17), one(19), two(28, 24), two(29, 25), two(30, 26), two(31, 27), one(35)}, 47},
	// PPG Wave 2.2: envelope 2 (loudness), then envelope 1 (filter and waves).
	{{one(3), one(4), one(5), two(12, 8), two(13, 9), two(14, 10), two(15, 11), one(18)}, 56},
	// DX7: no filter; Cutoff = its modulators (LiveSlots.hpp), Reso = the FEEDBACK (as the
	// TX81Z); the stages of the six operator envelopes.
	{{none(), one(fm7::PARAM_FEEDBACK), none(), sixOps(fm7::OP_RATE + 0, true), sixOps(fm7::OP_RATE + 1, true), sixOps(fm7::OP_LEVEL + 2, false),
	  sixOps(fm7::OP_RATE + 3, true), one(fm7::PARAM_LFO_SPEED)},
	 fm7::PARAM_MASTER_TUNE},
	// Polysix: one envelope; MG FREQ.
	{{one(2), one(3), one(4), one(9), one(10), one(11), one(12), one(6)}, 46},
	// Solina: CRESCENDO is its attack, SUSTAIN its release; (lot 19) Decay and Sustain added.
	{{none(), none(), none(), one(pushsolina::P_CRESCENDO), added(ENV_DECAY), added(ENV_SUSTAIN), one(pushsolina::P_SUSTAIN), none()}, pushsolina::P_TUNING},
	// Virus B: AMP envelope, then FILTER envelope; LFO 1.
	{{one(16), one(17), one(18), two(32, 24), two(33, 25), two(34, 26), two(36, 28), one(64)}, -1},
	// JP-8000: amplifier envelope, then filter envelope; LFO 1.
	{{one(16), one(17), one(19), two(28, 24), two(29, 25), two(30, 26), two(31, 27), one(36)}, -1},
	// CZ-101: no filter, no ADSR: its eight-step envelopes and its DCW (LiveSlots.hpp); the vibrato rate.
	{{none(), none(), none(), none(), none(), none(), none(), one(10)}, 134},
	// PS-3100: EXPAND is its envelope on the filters; RELEASE is a switch of three places
	// (DAMPED, HALF, RELEASE from the shortest: upside down).
	{{one(0), one(1), one(2), one(4), one(5), one(6), Slot{1, {{7, true}}}, one(31)}, 20},
	// Mono/Poly: VCA envelope, then VCF envelope; MG1.
	{{one(0), one(1), one(2), two(8, 4), two(9, 5), two(10, 6), two(11, 7), one(41)}, 31},
	// Nord Lead 2: amplifier envelope, then filter envelope; LFO 1.
	{{one(9), one(10), one(11), two(20, 16), two(21, 17), two(22, 18), two(23, 19), one(28)}, 50},
	// (2026-11-17, SONS2) Tine EP and Reed EP: the amp's TONE, the BARK / GROWL, the
	// HAMMER (velocity -> brightness), DECAY, the damper's RELEASE, the tremolo's
	// rate. (lot 19) Struck by a hammer: Attack and Sustain are added.
	{{one(keys::EPP_TONE), one(keys::EPP_BARK), one(keys::EPP_HAMMER), added(ENV_ATTACK), one(keys::EPP_DECAY), added(ENV_SUSTAIN), one(keys::EPP_RELEASE),
	  one(keys::EPP_TREMRATE)},
	 keys::EPP_TUNE},
	{{one(keys::EPP_TONE), one(keys::EPP_BARK), one(keys::EPP_HAMMER), added(ENV_ATTACK), one(keys::EPP_DECAY), added(ENV_SUSTAIN), one(keys::EPP_RELEASE),
	  one(keys::EPP_TREMRATE)},
	 keys::EPP_TUNE},
	// Tonewheel Organ: TONE; Reso = the upper drawbars together (2 2/3' .. 1': the
	// bite of the registration); the key CLICK; the percussion's decay; the
	// scanner's speed. So MUTATE and GEN move the registration as they move a
	// filter elsewhere. (lot 19) A key is on or off: Attack and Release are added.
	// (29/12) And Sustain, reached in the time of Decay (it was the 16' and 5 1/3' together).
	{{one(keys::OGP_TONE), Slot{5, {{keys::OGP_DRAW0 + 4, false}, {keys::OGP_DRAW0 + 5, false}, {keys::OGP_DRAW0 + 6, false},
	                                {keys::OGP_DRAW0 + 7, false}, {keys::OGP_DRAW0 + 8, false}}},
	  one(keys::OGP_CLICK), added(ENV_ATTACK), one(keys::OGP_PERCDECAY), added(ENV_SUSTAIN), added(ENV_RELEASE), one(keys::OGP_SCAN)},
	 keys::OGP_TUNE},
	// Choir (SONS2 voix): BRIGHT, SHARP, its envelope, VIB RATE; no tune of its own.
	{{one(choir::P_BRIGHT), one(choir::P_SHARP), none(), one(choir::P_ATTACK), one(choir::P_DECAY), one(choir::P_SUSTAIN), one(choir::P_RELEASE), one(choir::P_VIB_RATE)}, -1},
	// (2026-11-17, SONS3) Chiptune: no filter but the console's output (TONE), no
	// resonance, no filter envelope; the volume by the frame; the vibrato's rate.
	{{one(synths::chip::CP_TONE), none(), none(), one(synths::chip::CP_ATTACK), one(synths::chip::CP_DECAY), one(synths::chip::CP_SUSTAIN),
	  one(synths::chip::CP_RELEASE), one(synths::chip::CP_VIBRATE)},
	 synths::chip::CP_TUNE},
	// Hoover: its filter and its one envelope; the PWM's rate.
	{{one(synths::hoover::HP_CUTOFF), one(synths::hoover::HP_RESO), one(synths::hoover::HP_ENVAMT), one(synths::hoover::HP_ATTACK),
	  one(synths::hoover::HP_DECAY), one(synths::hoover::HP_SUSTAIN), one(synths::hoover::HP_RELEASE), one(synths::hoover::HP_PWMRATE)},
	 synths::hoover::HP_TUNE},
	// (SONS3) Bowed: Bright, Wood (the body), Accent (the velocity's bite), Attack, Ring (the pizz),
	// Release, Vib Rate. (29/12) Sustain is added, reached in the time of Ring (it was the bow's speed).
	{{one(bowed::P_BRIGHT), one(bowed::P_WOOD), one(bowed::P_ACCENT), one(bowed::P_ATTACK), one(bowed::P_RING), added(ENV_SUSTAIN),
	  one(bowed::P_RELEASE), one(bowed::P_VIB_RATE)},
	 bowed::P_TUNE},
	// (SONS3) Winds: Bright, Embouch (the reed, the lips), Tongue, Attack, Decay (added), Breath, Release, Vib Rate.
	{{one(winds::P_BRIGHT), one(winds::P_EMBOUCH), one(winds::P_TONGUE), one(winds::P_ATTACK), added(ENV_DECAY), one(winds::P_BREATH),
	  one(winds::P_RELEASE), one(winds::P_VIB_RATE)},
	 winds::P_TUNE},
	// (2026-11-18, SONS4) Piano: TONE and the LID; Reso = the open strings; Env
	// Amt = the hammers' hardness; DECAY, the dampers' RELEASE; no LFO. (lot 19)
	// Attack and Sustain are added (a struck string; the pedal stays the player's).
	{{two(cordes::piano::PP_TONE, cordes::piano::PP_LID), one(cordes::piano::PP_RESONANCE), one(cordes::piano::PP_HARDNESS), added(ENV_ATTACK),
	  one(cordes::piano::PP_DECAY), added(ENV_SUSTAIN), one(cordes::piano::PP_RELEASE), none()},
	 cordes::piano::PP_TUNE},
	// Plucked strings: TONE; Reso = the BODY; Env Amt = the PICK; DECAY, RELEASE; Attack and Sustain added.
	{{one(cordes::pluck::PL_TONE), one(cordes::pluck::PL_BODY), one(cordes::pluck::PL_PICK), added(ENV_ATTACK), one(cordes::pluck::PL_DECAY), added(ENV_SUSTAIN),
	  one(cordes::pluck::PL_RELEASE), none()},
	 cordes::pluck::PL_TUNE},
	// Mallets: BRIGHT; Reso = the TUBE; Env Amt = the mallet's HARDNESS; DECAY,
	// the dampers' RELEASE; the LFO = the vibraphone's motor; Attack and Sustain added.
	{{one(cordes::mallet::MP_BRIGHT), one(cordes::mallet::MP_TUBE), one(cordes::mallet::MP_HARDNESS), added(ENV_ATTACK), one(cordes::mallet::MP_DECAY),
	  added(ENV_SUSTAIN), one(cordes::mallet::MP_RELEASE), one(cordes::mallet::MP_TREMRATE)},
	 cordes::mallet::MP_TUNE},
	// (2026-11-19, réanalyse 3) Drones: BRIGHT (how hard the reeds are blown); Reso = the BODY;
	// Env Amt = the WHISTLE (the overtone); ATTACK; Decay and Sustain added (a reed holds);
	// RELEASE; the LFO = the bellows (PUMP RATE).
	{{one(drones::P_BRIGHT), one(drones::P_BODY), one(drones::P_WHISTLE), one(drones::P_ATTACK), added(ENV_DECAY), added(ENV_SUSTAIN), one(drones::P_RELEASE),
	  one(drones::P_PUMP_RATE)},
	 drones::P_TUNE},
	// (2026-11-23, lot v2 moteurs) Vector: its four-pole filter, both envelopes
	// together (the loudness one shown); the LFO = the MOTION's rate.
	{{one(vecsyn::P_CUTOFF), one(vecsyn::P_RESO), one(vecsyn::P_ENVAMT), two(vecsyn::P_ATTACK, vecsyn::P_FATTACK),
	  two(vecsyn::P_DECAY, vecsyn::P_FDECAY), two(vecsyn::P_SUSTAIN, vecsyn::P_FSUSTAIN), two(vecsyn::P_RELEASE, vecsyn::P_FRELEASE),
	  one(vecsyn::P_MOT_RATE)},
	 vecsyn::P_TUNE},
	// Additive: Cutoff = the brightness (SLOPE upside down: more = brighter); Reso =
	// the formant's narrowness (WIDTH upside down); Env Amt = the spectral envelope;
	// its envelope; the LFO = the formant's SWEEP RT.
	{{Slot{1, {{static_cast<int16_t>(addpoly::P_SLOPE), true}}}, Slot{1, {{static_cast<int16_t>(addpoly::P_WIDTH), true}}},
	  one(addpoly::P_SPECENV), one(addpoly::P_ATTACK), one(addpoly::P_DECAY), one(addpoly::P_SUSTAIN), one(addpoly::P_RELEASE),
	  one(addpoly::P_SWEEPRT)},
	 addpoly::P_TUNE},
	// Poly SEM: the SEM's filter, ENV 1 (the VCA's, shown) with ENV 2 (the VCF's); its LFO.
	{{one(polysem::P_CUTOFF), one(polysem::P_RESO), one(polysem::P_ENVAMT), two(polysem::P_ATTACK, polysem::P_FATTACK),
	  two(polysem::P_DECAY, polysem::P_FDECAY), two(polysem::P_SUSTAIN, polysem::P_FSUSTAIN), two(polysem::P_RELEASE, polysem::P_FRELEASE),
	  one(polysem::P_LFORATE)},
	 polysem::P_TUNE},
	// CS-80: Cutoff = the two low-pass filters together; Reso = their resonances; Env
	// Amt = AL (the filter envelope's attack level); Attack (the filter's with it),
	// Decay, Sustain, Release; the LFO = the sub-oscillator's VIB RATE.
	{{two(cs80::P_ILPF, cs80::P_IILPF), two(cs80::P_IRESO, cs80::P_IIRESO), one(cs80::P_AL), two(cs80::P_ATTACK, cs80::P_FATTACK),
	  two(cs80::P_DECAY, cs80::P_FDECAY), one(cs80::P_SUSTAIN), two(cs80::P_RELEASE, cs80::P_FRELEASE), one(cs80::P_VIBRATE)},
	 cs80::P_TUNE},
	// (v3 POLLEN) Grains: its low-pass; Env Amt = nothing (the cloud has no filter
	// envelope); the envelope of a key; the LFO = the DRIFT of the position.
	{{one(pollen::P_CUTOFF), one(pollen::P_RESO), none(), one(pollen::P_ATTACK), one(pollen::P_DECAY), one(pollen::P_SUSTAIN),
	  one(pollen::P_RELEASE), one(pollen::P_DRIFTRT)},
	 pollen::P_TUNE},
	// (v3 SOURCE) VP-330: Cutoff = the tone after the bank; Reso = nothing; Env Amt =
	// nothing; the carrier's envelope; no LFO (the ensemble's are fixed, as the VP-330's).
	{{one(srcvox::vocod::P_CUTOFF), none(), none(), one(srcvox::vocod::P_ATTACK), one(srcvox::vocod::P_DECAY),
	  one(srcvox::vocod::P_SUSTAIN), one(srcvox::vocod::P_RELEASE), none()},
	 srcvox::vocod::P_TUNE},
	// Speak: Cutoff = the TONE after the toy; its attack and release (a word is said to its end); Decay and Sustain added.
	{{one(srcvox::speak::P_TONE), none(), none(), one(srcvox::speak::P_ATTACK), added(ENV_DECAY), added(ENV_SUSTAIN), one(srcvox::speak::P_RELEASE), none()},
	 srcvox::speak::P_TUNE},
	// Harmonizer: the tone; the envelope of a key.
	{{one(srcvox::harmo::P_CUTOFF), none(), none(), one(srcvox::harmo::P_ATTACK), one(srcvox::harmo::P_DECAY),
	  one(srcvox::harmo::P_SUSTAIN), one(srcvox::harmo::P_RELEASE), none()},
	 srcvox::harmo::P_TUNE},
	// (lot 0312) Wave Terrain: its low-pass; Env Amt = the envelope on the orbit's
	// SIZE (the brightness); its envelope; the LFO = the surface's ROTATE.
	{{one(terrain::P_CUTOFF), one(terrain::P_RESO), one(terrain::P_ENVSIZE), one(terrain::P_ATTACK), one(terrain::P_DECAY),
	  one(terrain::P_SUSTAIN), one(terrain::P_RELEASE), one(terrain::P_ROTATE)},
	 terrain::P_TUNE},
	// (lot 1412) Onde: filter 1; Env Amt = ENV 2 on it; ENV 1 (the amp; ENV 2 apart:
	// the anchor of MUTATE gives back exactly what it moved); the LFO = LFO 1.
	{{one(onde::filtP(0, onde::FP_CUTOFF)), one(onde::filtP(0, onde::FP_RESO)), one(onde::filtP(0, onde::FP_ENVAMT)),
	  one(onde::envP(0, 0)), one(onde::envP(0, 1)), one(onde::envP(0, 2)), one(onde::envP(0, 3)), one(onde::lfoP(0, onde::LF_RATE))},
	 onde::P_TUNE},
	// (lot 2412 moteurs) TX81Z, no filter: Cutoff = the INDEX (the brightness of FM), Reso =
	// the FEEDBACK, Env Amt = the envelope on the index; both envelopes; the vibrato's rate.
	{{one(tx81z::P_INDEX), one(tx81z::P_FEEDBACK), one(tx81z::P_ENVIDX), one(tx81z::P_ATTACK), two(tx81z::P_DECAY, tx81z::P_MDECAY),
	  one(tx81z::P_SUSTAIN), one(tx81z::P_RELEASE), one(tx81z::P_LFORATE)},
	 tx81z::P_TUNE},
	// Farfisa: BRIGHT; no resonance; Env Amt = the percussion, Decay its length; ATTACK,
	// RELEASE; a key held holds: Sustain added; the LFO = the vibrato's rate.
	{{one(farfisa::P_BRIGHT), none(), one(farfisa::P_PERC), one(farfisa::P_ATTACK), one(farfisa::P_PERCDEC), added(ENV_SUSTAIN), one(farfisa::P_RELEASE),
	  one(farfisa::P_VIBRATE)},
	 farfisa::P_TUNE},
	// (2026-12-25) Rarities: what its six instruments share.
	{{one(rare::P_CUTOFF), one(rare::P_RESO), one(rare::P_ENVAMT), one(rare::P_ATTACK), one(rare::P_DECAY), one(rare::P_SUSTAIN),
	  one(rare::P_RELEASE), one(rare::P_LFORATE)},
	 rare::P_TUNE},
	// (lot 2412 moteurs 3) Scanned, no filter: Cutoff = BRIGHT, Reso = the hand that stirs,
	// Env Amt = the velocity's push on the string; the envelope; the vibrato's rate.
	{{one(scannedpoly::P_BRIGHT), one(scannedpoly::P_STIR), one(scannedpoly::P_HIT), one(scannedpoly::P_ATTACK), one(scannedpoly::P_DECAY),
	  one(scannedpoly::P_SUSTAIN), one(scannedpoly::P_RELEASE), one(scannedpoly::P_LFORATE)},
	 scannedpoly::P_TUNE},
	// (2026-12-25, moteurs 4) Eighties: what its five instruments share.
	{{one(eighty::P_CUTOFF), one(eighty::P_RESO), one(eighty::P_ENVAMT), one(eighty::P_ATTACK), one(eighty::P_DECAY), one(eighty::P_SUSTAIN),
	  one(eighty::P_RELEASE), one(eighty::P_LFORATE)},
	 eighty::P_TUNE},
	// (2026-12-25, moteurs 5) Digital: what its eight chips share.
	{{one(digital::P_CUTOFF), one(digital::P_RESO), one(digital::P_ENVAMT), one(digital::P_ATTACK), one(digital::P_DECAY), one(digital::P_SUSTAIN),
	  one(digital::P_RELEASE), one(digital::P_LFORATE)},
	 digital::P_TUNE},
};

// Only exact aliases. A macro moving two envelopes still needs both native dials.
inline int commonAlias(int engine, int param) {
	if (param < 0) return -1;
	for (int k = 0; k < C_COUNT; ++k) {
		const Slot& s = kCommon[engine].slot[k];
		if (s.count == 1 && !s.t[0].invert && s.t[0].param == param && !commonLive(engine, k))
			return k;
	}
	return -1;
}
inline bool commonMapped(int engine, int slot) { return kCommon[engine].slot[slot].count > 0 || commonLive(engine, slot); }
/// (29/12) Where Sustain was no level of the sound before: the low drawbars of the ORGAN, the speed of the
/// bow of BOWED (both still on the engine's own page). A lock of then goes to them (Canopee::lockOfKey).
constexpr bool sustainMoved(int engine) { return engine == E_ORGAN || engine == E_BOWED; }
constexpr int sustainBefore(int engine) { return engine == E_ORGAN ? static_cast<int>(keys::OGP_DRAW0) : static_cast<int>(bowed::P_SPEED); }
/// (lot 19) The slots of the envelope CANOPÉE adds: "--" before it.
constexpr bool commonAdded(int engine, int slot) {
	return slot >= C_ATTACK && slot <= C_RELEASE && ((envAdded(engine) >> (slot - C_ATTACK)) & 1) != 0;
}
static_assert(C_DECAY == C_ATTACK + ENV_DECAY && C_SUSTAIN == C_ATTACK + ENV_SUSTAIN && C_RELEASE == C_ATTACK + ENV_RELEASE, "the stages in the order of the page");
/// (lot 19) What such a slot does, for the tooltip of the editor; nullptr = a control of the engine.
constexpr const char* envHelp(int engine, int slot) {
	if (slot == C_DECAY && !commonAdded(engine, slot) && commonAdded(engine, C_SUSTAIN))
		return "The engine's own decay, and the time the sound takes to fall to Sustain.";
	if (!commonAdded(engine, slot))
		return nullptr;
	switch (slot) {
		case C_ATTACK: return "Added by CANOPEE: how long each note takes to rise. 0 = the engine's own start.";
		case C_DECAY:
			return engine == E_WINDS ? "Added by CANOPEE: each breath starts louder than Sustain holds it, and falls to it in this time. 0 = none."
			                         : "Added by CANOPEE: the time the sound takes to fall to Sustain, once it has risen.";
		case C_SUSTAIN: return "Added by CANOPEE: the level the sound falls to, in the time of Decay. 100% = as the engine plays.";
		default: return "Added by CANOPEE: how long a key let go still sounds. 0 = it stops at once.";
	}
}
/// (lot 7) The slots that were "--" before it: a sound of a session saved until then may have a
/// route, a lane or ENERGY aimed at them, which moved nothing (Canopee::oldCommon). (lot 19) Those
/// of the added envelope too.
constexpr bool commonNew(int engine, int slot) {
	return commonLive(engine, slot) || (engine == E_DX7 && slot == C_RESO) || (engine == E_PS3100 && slot == C_RELEASE) || commonAdded(engine, slot);
}

/// The value the common control shows: its first target as a dial, 0.0-10.0
/// over its travel (upside down for an inverted one), or "--".
inline void commonValue(const Host& h, int slot, char* buf, size_t size) {
	if (commonLive(h.engine, slot)) {
		LiveSlot v;
		liveSlot(h.engine, slot, [&h](int p) { return h.get(p); }, v);
		if (v.count == 0)
			std::snprintf(buf, size, "--");
		else
			core::fmtValue(core::FMT_PCT, v.shown, buf, size);
		return;
	}
	const Slot& s = kCommon[h.engine].slot[slot];
	if (s.count == 0) {
		std::snprintf(buf, size, "--");
		return;
	}
	// (corr2 onde, O8, G25) an engine with its own words (ONDE: Hz, oct, ms) writes the
	// common control as its own page writes the same setting: one notation, not two
	if (!s.t[0].invert && h.paramText(s.t[0].param, buf, size))
		return;
	float n = h.norm(s.t[0].param);
	if (s.t[0].invert)
		n = 1.f - n;
	core::fmtValue(core::FMT_PCT, n, buf, size);  // (corr surface, B4) a percent, as the engine's pages (was 0.0-10.0)
}

/// A turn of the common control: each target moves by the encoder law of the
/// instruments (2 % of its travel per step, a tenth with Shift), in its own
/// range; a stepped one by one position at least.
constexpr float kCutoffFloor = 0.2f;
/// (corr3) Where Cutoff is a TONE, a BRIGHT or the INDEX of FM, its low end is heard: no floor.
constexpr bool cutoffIsTone(int e) { return e == E_TINE || e == E_REED || e == E_ORGAN || e == E_CHIP || e == E_FARFISA || e == E_TX81Z; }
inline void commonTurn(Host& h, int slot, int delta, bool fine, bool factory = false) {
	if (commonLive(h.engine, slot)) {  // (a hand's turn goes through Canopee::liveMove, which remembers the shape)
		LiveSlot v;
		liveSlot(h.engine, slot, [&h](int p) { return h.get(p); }, v);
		const float d = 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
		for (int i = 0; i < v.count; i++) {
			const int id = v.t[i].param;
			h.set(id, h.get(id) + d * v.t[i].way * (h.hi[id] - h.lo[id]));
		}
		return;
	}
	const Slot& s = kCommon[h.engine].slot[slot];
	for (int i = 0; i < s.count; i++) {
		int id = s.t[i].param;
		int d = s.t[i].invert ? -delta : delta;
		float span = h.hi[id] - h.lo[id];
		// Keep the old travel only when building factory sounds. A hand
		// starts at the same value and moves as far as the native dial.
		const bool floored = factory && slot == C_CUTOFF && !cutoffIsTone(h.engine) && !h.stepped(id) && span > 0.f && !s.t[i].invert;
		const float floor = h.lo[id] + kCutoffFloor * span;
		float travel = floored ? h.hi[id] - floor : span;
		float step = travel * 0.02f * static_cast<float>(d) * (fine ? 0.1f : 1.f);
		if (h.stepped(id) && std::fabs(step) < 1.f)
			step = d > 0 ? 1.f : -1.f;
		float was = h.get(id), to = was + step;
		if (floored && d < 0 && to < floor)
			to = was < floor ? was : floor;
		else if (floored && d > 0 && was < floor)
			to = floor;  // set lower: the first step up lands where it is heard
		h.set(id, to);
	}
}

}  // namespace canopee
