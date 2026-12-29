#pragma once
// (corr console, A10 and A12, 14/12) Two gestures that fill an insert at once.
//
// DICE INSERT (A10): an effect and its settings drawn for the style of the rack
// (core/RackGen.hpp genres, gathered in five groups) and the role of the
// channel (drums, bass, lead, pad, voice: what machine feeds it), in the slot
// shown (A or B), its MIX 30-60 %. Only effects that keep the sound (no gate,
// no freeze, no feedback scream, no vocoder without its voice); each setting
// near its default (the risky ones held lower: feedback, drive, resonance);
// FILTER+ its MODE for the role; slot B its BAND for the role, half the time.
// Core: New on the INSERT page (Volume, Device, an insert shown); Undo takes
// it back (the console's Undo keeps the insert).
//
// CHAINS (A12): a Core channel made a VOICE or a GUITAR in one gesture (Shift +
// New on the INSERT page; again = the other one). VOICE: the strip's filter a
// high-pass at 100 Hz, its COMP, DE-ESS in A, PITCH TUNE in B (DELAY 2 when
// asked), send A 15 %. GUITAR: the strip's GATE, GTR AMP in A, an echo (RE-201)
// in B, send A 15 %. What is not the insert (strip, send) is given back to Core
// in a Chain to apply. Pure C++17, no Rack.
#include "Insert.hpp"
#include "RackGen.hpp"

#include <cstdint>
#include <cstring>

namespace core {
namespace insdice {

enum Role { R_DRUMS, R_BASS, R_LEAD, R_PAD, R_VOICE, R_ANY, kRoles };
constexpr const char* kRoleNames[kRoles] = {"DRUMS", "BASS", "LEAD", "PAD", "VOICE", "ANY"};
enum Group { GR_PSY, GR_CHILL, GR_HARD, GR_ACID, GR_OWN, kGroups };

/// The role of a channel by what feeds it (its Push name: "Foret", "RACINE"...;
/// a cable from outside the house: a voice).
/// (corr2 console, A13) ONDE: a bass or a lead by its note (`note`: the machine's
/// MIDI note of the moment or the middle of its range, -1 unknown: a lead).
inline bool nameIs(const char* name, const char* key) {
	size_t i = 0;
	while (key[i] && name[i] && (name[i] == key[i] || name[i] == key[i] + ('a' - 'A')))
		i++;
	return !key[i];
}
inline int roleOfName(const char* name, bool external, int note = -1) {
	if (external)
		return R_VOICE;
	if (!name)
		return R_ANY;
	if (nameIs(name, "ONDE"))  // (corr2 console, A13)
		return note >= 0 && note < 48 ? R_BASS : R_LEAD;
	static const struct {
		const char* key;
		int role;
	} kWho[] = {{"FORET", R_DRUMS},  {"FRICHE", R_DRUMS}, {"RECOLTE", R_DRUMS}, {"RACINE", R_BASS}, {"SPORE", R_BASS}, {"CANOPEE", R_PAD},
	            {"BRUME", R_PAD},    {"LIANE", R_PAD},    {"CHANT", R_LEAD},    {"ROSEE", R_LEAD},
	            // (corr2 console, A13, G11) the machines that had none
	            {"GRAINE", R_DRUMS}, {"EPINE", R_DRUMS},  {"POLLEN", R_PAD},    {"SOURCE", R_PAD}};
	for (const auto& w : kWho) {
		size_t i = 0;
		while (w.key[i] && name[i] && (name[i] == w.key[i] || name[i] == w.key[i] + ('a' - 'A')))
			i++;
		if (!w.key[i])
			return w.role;
	}
	return R_ANY;
}

inline int groupOf(int genre) {
	namespace rg = core::rackgen;
	switch (genre) {
		case rg::G_FOREST:
		case rg::G_FULLON:
		case rg::G_GOA:
		case rg::G_DARKPSY:
		case rg::G_HITECH:
		case rg::G_PROG:
		case rg::G_TRANCE:  // (fusion) the 16 genres of corr genres: their nearest group
		case rg::G_HOUSE:
		case rg::G_DISCO:
		case rg::G_FUNK: return GR_PSY;
		case rg::G_PSYCHILL:
		case rg::G_DOWNTEMPO:
		case rg::G_AMBIENT:
		case rg::G_DUB:
		case rg::G_DUBTECH:  // (fusion)
		case rg::G_TRIPHOP:
		case rg::G_HIPHOP:
		case rg::G_AFRO:
		case rg::G_WORLD:
		case rg::G_JAZZ:
		case rg::G_SWING: return GR_CHILL;
		case rg::G_TECHNO:
		case rg::G_HARDTECHNO:
		case rg::G_TEKNO:
		case rg::G_TRIBE:
		case rg::G_HARDTEK:
		case rg::G_HARDCORE:
		case rg::G_MINIMAL:  // (fusion)
		case rg::G_DNB:
		case rg::G_BREAKS:
		case rg::G_IDM: return GR_HARD;
		case rg::G_ACID:
		case rg::G_MENTAL:
		case rg::G_ACIDCORE: return GR_ACID;
		default: return GR_OWN;  // (fusion) CLASSIC too: the role's list alone
	}
}

/// The effects a role draws from (keys of kInsertSpecs, nullptr-ended).
inline const char* const* roleList(int role) {
	static const char* const drums[] = {"COMP", "TRANSIENT", "TAPE", "FILTERP", "PHASER", "FLANGER", "SYNCDLY", "PLATE", "EQ", "BIASTUBE", "NONLIN", "RESEQ", "HAMMER", "DISPERSE", "SUBWOOF", "REEL", "BITSEQ", nullptr};
	static const char* const bass[] = {"FILTERP", "SCREAMER", "TAPE", "COMP", "PHASE90", "JUNO", "FILTER", "BIASTUBE", "PLL", "HAMMER", "SUBWOOF", "SWEEPSYN", nullptr};
	static const char* const lead[] = {"DELAY2", "SYNCDLY", "ECHOREC", "PHASER", "FLANGER", "PLATE", "VIBE", "FILTERP", "ADT", "ECHOPHN", "DUOSHIFT", "TARECHO", "NONLIN", "ROOM250", "RESEQ", "PLL", "VARICLK", "SPECDLY", "FLYBY", "HOSE", "FORMANT", "TRIECHO", "DIVE", "SWEEPSYN", "ORBIT3D", nullptr};
	static const char* const pad[] = {"LEX224", "PLATE", "JUNO", "DIM320", "TREMOLO", "FILTERP", "GRAINDLY", "SHIMMER", "WIDTH", "ERBE", "BLACKHL", "MIST", "MEMDRIFT", "STRETCH", "DUOSHIFT", "ROOM250", "RESEQ", "GRISTLE", "CODEC", "SPECDLY", "FORMANT", "FLYBY", "DISPERSE", "REEL", "TRIECHO", "BITSEQ", "ORBIT3D", nullptr};
	static const char* const voice[] = {"DEESS", "COMP", "PLATE", "DELAY2", "ADT", "EQ", "DUOSHIFT", "ROOM250", "CODEC", "HOSE", "FORMANT", "HAMMER", "TRIECHO", nullptr};
	static const char* const any[] = {"FILTERP", "PHASER", "DELAY2", "PLATE", "TAPE", "COMP", "JUNO", "SYNCDLY", "WEARLOOP", "GRISTLE", "TIMEBEND", "VARICLK", nullptr};
	switch (role) {
		case R_DRUMS: return drums;
		case R_BASS: return bass;
		case R_LEAD: return lead;
		case R_PAD: return pad;
		case R_VOICE: return voice;
		default: return any;
	}
}
/// What the style adds to it.
inline const char* const* groupList(int group) {
	static const char* const psy[] = {"PHASER", "SYNCDLY", "FILTERP", "FLANGER", "MICROLP", "GRISTLE", "TIMEBEND", "FLYBY", "DIVE", "TRIECHO", "ORBIT3D", nullptr};
	static const char* const chill[] = {"DUBECHO", "SPRING", "TAPE", "SPACEST", "GENLOSS", "WEARLOOP", "TARECHO", "CODEC", "HOSE", "VARICLK", "SPECDLY", nullptr};
	static const char* const hard[] = {"CRUSH", "COMP", "TAPE", "TRANSIENT", "GRISTLE", "NONLIN", "CHAINSAW", "HAMMER", "TIMEBEND", "FLIPDYN", "BITSEQ", nullptr};
	static const char* const acid[] = {"FILTERP", "SCREAMER", "DELAY2", "RAT", "XONE", "PLL", "UNSTABLE", "DISPERSE", "SWEEPSYN", "DIVE", nullptr};
	static const char* const own[] = {nullptr};
	switch (group) {
		case GR_PSY: return psy;
		case GR_CHILL: return chill;
		case GR_HARD: return hard;
		case GR_ACID: return acid;
		default: return own;
	}
}

struct Rng {
	uint32_t s;
	explicit Rng(uint32_t seed) : s(seed ? seed : 0x9E3779B9u) {}
	uint32_t next() {
		s ^= s << 13;
		s ^= s >> 17;
		s ^= s << 5;
		return s;
	}
	float uniform() { return static_cast<float>(next() >> 8) * (1.f / 16777216.f); }
	int below(int n) { return n > 0 ? static_cast<int>(next() % static_cast<uint32_t>(n)) : 0; }
};

inline bool keyHas(const char* key, const char* part) { return std::strstr(key, part) != nullptr; }

/// The settings of effect `f` drawn near their defaults (in s.p[f]).
inline void drawSettings(InsertState& s, int f, int role, Rng& rng) {
	const InsertSpec& sp = insertSpec(f);
	for (int k = 0; k < sp.count; k++) {
		const InsertParam& p = sp.p[k];
		float& v = s.p[f][k];
		if (p.steps > 0) {
			// The choices of a model / type / rate / grid: any; the others kept.
			if (keyHas(p.key, "MODEL") || keyHas(p.key, "TYPE") || keyHas(p.key, "RATE") || keyHas(p.key, "GRID") || keyHas(p.key, "SYNC"))
				v = static_cast<float>(rng.below(p.steps));
			else
				v = p.def;
			continue;
		}
		if (keyHas(p.key, "LEVEL") || keyHas(p.key, "OUTPUT") || keyHas(p.key, "VOLUME") || keyHas(p.key, "MIX") || keyHas(p.key, "MAKEUP") ||
		    keyHas(p.key, "LISTEN") || keyHas(p.key, "ENV") || keyHas(p.key, "DEPTH") ||
		    keyHas(p.key, "ECHO") || keyHas(p.key, "INSTRUMENT") || keyHas(p.key, "BASS") || keyHas(p.key, "TREBLE")) {
			v = p.def;  // the level stays the effect's own (and a filter's sweep its own)
			continue;
		}
		float x = p.def + 0.3f * (rng.uniform() - 0.5f);
		float hi = 0.95f;
		if (keyHas(p.key, "FEEDBACK") || keyHas(p.key, "REGEN") || keyHas(p.key, "REPEAT") || keyHas(p.key, "INTENS") || keyHas(p.key, "FB"))
			hi = 0.6f;
		if (keyHas(p.key, "DRIVE") || keyHas(p.key, "GAIN") || keyHas(p.key, "FUZZ") || keyHas(p.key, "DIST"))
			hi = 0.5f;
		if (keyHas(p.key, "RESO") || !std::strcmp(p.key, "RES"))  // not THRESHOLD
			hi = 0.4f;  // (a ladder loses its bass as it rings)
		if (keyHas(p.key, "CUTOFF") || (keyHas(p.key, "FREQ") && sp.family == IFAM_FILTER))  // an EQ's stay near their own
			x = 0.68f + 0.26f * rng.uniform();  // (a low-pass that keeps the body: the level stays)
		v = x < 0.05f ? 0.05f : (x > hi ? hi : x);
	}
	// The filters: models whose pass band is flat (not the 303's, which loses
	// 12 dB at 100 Hz, nor the WASP or POLYSIX, 3 dB under the others, nor the band-pass ones), a mode the role likes: drums and
	// voice a high-pass under the body, the others a low-pass (a band-pass
	// takes 10 dB off a mix: not drawn).
	if (f == IFX_FILTER) {
		static const int kFlat[] = {housefx::M_LADDER, housefx::M_MS20, housefx::M_SEM};
		s.p[f][2] = static_cast<float>(kFlat[rng.below(3)]);
	}
	// (lot 2412) XONE: a low-pass or a high-pass, as FILTER+; the pitches that stay in
	// tune with the dry; any of MICROLP's ways.
	if (f == IFX_XONE) {
		const bool hp = role == R_DRUMS || role == R_VOICE;
		s.p[f][2] = static_cast<float>(hp ? ins25::XT_HP : ins25::XT_LP);
		if (hp)
			s.p[f][0] = 0.1f + 0.12f * rng.uniform();
	}
	if (f == IFX_MIST || f == IFX_ECHOPHN) {
		static const float kMistPitch[] = {0.5f, 0.75f, 0.25f, 0.5f}, kEchoPitch[] = {0.5f, 0.755f, 0.245f, 0.5f};
		s.p[f][f == IFX_MIST ? 2 : 1] = f == IFX_MIST ? kMistPitch[rng.below(4)] : kEchoPitch[rng.below(4)];
	}
	// (lot 2512) the pitches in tune with the dry; DUOSHIFT by its cents, one time in four by an octave.
	if (f == IFX_STRETCH) {
		static const float kPitch[] = {0.5f, 0.75f, 0.25f, 0.5f};
		s.p[f][2] = kPitch[rng.below(4)];
		s.p[f][4] = static_cast<float>(rng.below(2));
		s.p[f][5] = static_cast<float>(rng.below(ins26::kQualities));
	}
	if (f == IFX_WEARLOOP)
		s.p[f][3] = static_cast<float>(1 + rng.below(ins26::kTricks - 1));
	if (f == IFX_DUOSHIFT) {
		const float x = 0.03f + 0.07f * rng.uniform();
		const bool far = rng.below(4) == 0;
		s.p[f][0] = far ? 1.f : 0.5f + x;
		s.p[f][1] = far ? 0.f : 0.5f - x;
		s.p[f][2] = static_cast<float>(far ? 4 + rng.below(4) : rng.below(3));
	}
	// (lot 2512b) What a draw near the defaults would not show: a burst that falls or swells,
	// a wave and a mode, a setting that rings in two or three places, a multiple in tune.
	if (f == IFX_NONLIN) {
		s.p[f][0] = 0.25f + 0.55f * rng.uniform();
		s.p[f][1] = rng.below(4) == 0 ? 0.25f * rng.uniform() : 0.45f + 0.25f * rng.uniform();
		s.p[f][6] = rng.below(3) == 0 ? 1.f : 0.f;
	}
	if (f == IFX_ROOM250) {
		s.p[f][0] = 0.3f + 0.45f * rng.uniform();
		s.p[f][3] = 0.25f + 0.7f * rng.uniform();
	}
	if (f == IFX_GRISTLE) {
		s.p[f][0] = 0.35f + 0.55f * rng.uniform();
		s.p[f][3] = static_cast<float>(rng.below(ins27::kGristleWaves));
		s.p[f][4] = static_cast<float>(rng.below(3));
		if (rng.below(2) == 0)
			s.p[f][6] = 0.f;
		s.p[f][7] = rng.below(2) == 0 ? 0.f : 1.f;
	}
	if (f == IFX_RESEQ) {
		for (int k = 0; k < 7; k++)
			s.p[f][k] = 0.25f + 0.35f * rng.uniform();
		for (int n = 0; n < 2; n++)
			s.p[f][1 + rng.below(6)] = 0.78f + 0.17f * rng.uniform();
		if (role == R_DRUMS || role == R_BASS)
			s.p[f][0] = 0.55f;  // the body stays
		s.p[f][7] = 0.3f + 0.6f * rng.uniform();
	}
	if (f == IFX_CODEC) {
		s.p[f][0] = 0.4f + 0.45f * rng.uniform();
		s.p[f][1] = 0.2f + 0.7f * rng.uniform();
		s.p[f][4] = rng.below(3) == 0 ? 0.3f * rng.uniform() : 0.f;
		s.p[f][6] = 0.5f * rng.uniform();
	}
	if (f == IFX_PLL) {
		static const int kIn[] = {1, 2, 3, 4, 6, 7};  // an octave or a fifth of the note
		s.p[f][0] = static_cast<float>(kIn[rng.below(6)]);
		s.p[f][1] = static_cast<float>(rng.below(2) == 0 ? 1 : 3);
		s.p[f][3] = 0.6f * rng.uniform();
	}
	// (lot 2512c) The places that make each what it is; what would leave the dry (a sub, a clock) kept in tune.
	if (f == IFX_CHAINSAW) {
		s.p[f][1] = 0.6f + 0.3f * rng.uniform();
		s.p[f][2] = 0.6f + 0.35f * rng.uniform();
		s.p[f][3] = role == R_DRUMS || role == R_BASS ? 0.1f + 0.2f * rng.uniform() : 0.25f + 0.35f * rng.uniform();
	}
	if (f == IFX_UNSTABLE) {
		s.p[f][3] = 0.2f + 0.55f * rng.uniform();
		s.p[f][5] = role == R_DRUMS ? 0.f : 1.f;  // the squeal on Core's scale beside notes
	}
	if (f == IFX_VARICLK) {
		static const int kTimes[] = {6, 7, 8, 9, 10}, kClocksDrawn[] = {3, 3, 0, 5, 6};
		s.p[f][0] = static_cast<float>(kTimes[rng.below(5)]);
		s.p[f][2] = static_cast<float>(kClocksDrawn[rng.below(5)]);
		s.p[f][3] = rng.below(3) == 0 ? 0.35f * rng.uniform() : 0.02f + 0.04f * rng.uniform();
		s.p[f][5] = 0.f;
	}
	if (f == IFX_HOSE) {
		s.p[f][0] = rng.below(3) == 0 ? 0.15f + 0.3f * rng.uniform() : 0.6f + 0.2f * rng.uniform();
		s.p[f][3] = static_cast<float>(rng.below(3));
	}
	if (f == IFX_HAMMER) {
		s.p[f][3] = static_cast<float>(role == R_DRUMS ? 4 + rng.below(4) : 2 + rng.below(4));
		s.p[f][4] = static_cast<float>(1 + rng.below(2));
		s.p[f][6] = 0.5f;
	}
	if (f == IFX_SUBWOOF) {
		s.p[f][3] = 0.2f * rng.uniform();
		s.p[f][4] = 0.75f + 0.2f * rng.uniform();
		s.p[f][5] = role == R_DRUMS ? 0.f : 1.f;
	}
	if (f == IFX_DISPERSE) {
		s.p[f][0] = 0.15f + 0.5f * rng.uniform();
		s.p[f][5] = rng.below(3) == 0 ? 0.6f * rng.uniform() : 0.f;
		if (role == R_PAD || role == R_LEAD)
			s.p[f][4] = 0.3f + 0.5f * rng.uniform();
	}
	if (f == IFX_SPECDLY) {
		s.p[f][0] = static_cast<float>(8 + rng.below(5));
		s.p[f][1] = static_cast<float>(rng.below(5));
	}
	if (f == IFX_FLYBY) {
		s.p[f][0] = static_cast<float>(2 + rng.below(4));
		s.p[f][1] = 0.35f + 0.35f * rng.uniform();
		s.p[f][5] = 0.2f + 0.3f * rng.uniform();
	}
	if (f == IFX_ORBIT) {  // it goes round, two to sixteen bars, at arm's length or a little more
		s.p[f][1] = 0.45f + 0.2f * rng.uniform();
		s.p[f][2] = 0.3f + 0.25f * rng.uniform();
		s.p[f][3] = static_cast<float>(5 + rng.below(4));
		s.p[f][4] = static_cast<float>(rng.below(ins30::kOrbitPaths - 1));
		s.p[f][6] = 0.15f + 0.3f * rng.uniform();
	}
	if (f == IFX_TIMEBEND) {
		s.p[f][0] = static_cast<float>(rng.below(ins28::kBends));
		s.p[f][1] = static_cast<float>(1 + rng.below(3));
		s.p[f][2] = 1.f;
		s.p[f][3] = static_cast<float>(1 + rng.below(4));  // never always: the beat comes back
		s.p[f][4] = 0.9f;
	}
	if (f == IFX_FORMANT) {
		const float x = 0.12f + 0.2f * rng.uniform();
		s.p[f][0] = rng.below(2) == 0 ? 0.5f + x : 0.5f - x;
		s.p[f][2] = rng.below(4) == 0 ? 0.5f * rng.uniform() : 0.f;
		s.p[f][4] = 1.f;
	}
	// (lot 6, effets) What a draw near the defaults would not show, the notes in the key.
	if (f == IFX_FLIPDYN) {
		s.p[f][0] = 0.74f + 0.2f * rng.uniform();
		s.p[f][1] = 0.4f + 0.15f * rng.uniform();
	}
	if (f == IFX_TENSION) {  // a little of it: the hand takes it further
		s.p[f][0] = rng.below(3) == 0 ? 0.3f + 0.12f * rng.uniform() : 0.58f + 0.12f * rng.uniform();
		s.p[f][1] = static_cast<float>(1 + rng.below(4));
	}
	if (f == IFX_REEL) {
		static const float kSpeeds[] = {0.75f, 0.625f, 0.25f, 0.5f, 0.75f};
		s.p[f][0] = kSpeeds[rng.below(5)];
		s.p[f][1] = static_cast<float>(rng.below(ins29::kReelSnaps));
		s.p[f][3] = 0.6f * rng.uniform();
		s.p[f][5] = role == R_DRUMS ? 0.f : static_cast<float>(rng.below(2));
	}
	if (f == IFX_SWEEPSYN) {
		s.p[f][0] = static_cast<float>(role == R_BASS ? 0 : rng.below(ins29::kSynVoices));
		const float a = 0.72f + 0.25f * rng.uniform(), b = 0.25f + 0.3f * rng.uniform();
		const bool opens = rng.below(4) == 0;
		s.p[f][3] = opens ? b : a;
		s.p[f][4] = opens ? a : b;
		s.p[f][5] = 0.2f + 0.45f * rng.uniform();
	}
	if (f == IFX_TRIECHO) {
		s.p[f][0] = static_cast<float>(1 + rng.below(ins29::kTriTimes - 1));
		s.p[f][1] = static_cast<float>(rng.below(ins29::kTriChords));
		s.p[f][2] = static_cast<float>(rng.below(ins29::kTriWalks));
		s.p[f][4] = rng.below(4) == 0 ? 1.f : 0.f;
	}
	if (f == IFX_DIVE) {
		static const int kTo[] = {36, 12, 31, 48, 0, 24 + 12, 24 - 12};
		s.p[f][0] = static_cast<float>(kTo[rng.below(7)]);
		s.p[f][1] = 0.f;
		s.p[f][4] = static_cast<float>(1 + rng.below(ins29::kDiveEvery - 1));
		s.p[f][5] = static_cast<float>(rng.below(ins29::kDiveWays));
	}
	if (f == IFX_BITSEQ) {
		s.p[f][0] = static_cast<float>(rng.below(ins29::kSeqLines));
		s.p[f][1] = static_cast<float>(1 + rng.below(3));
		s.p[f][2] = static_cast<float>(rng.below(ins29::kSeqLens));
		s.p[f][4] = 0.2f + 0.7f * rng.uniform();
		s.p[f][7] = 0.4f + 0.5f * rng.uniform();  // under 0.4 the line hides behind the crusher (CRUSH 4.1 dB away, 6.1 at 0.7)
	}
	if (f == IFX_MICROLP)
		s.p[f][0] = static_cast<float>(rng.below(ins25::MC_COUNT));
	if (f == IFX_FPLUS) {
		bool hp = role == R_DRUMS || role == R_VOICE;
		static const int kFlatLp[] = {housefx::P_LADDER, housefx::P_MS20, housefx::P_SEM, housefx::P_CLEAN12, housefx::P_CLEAN24,
		                              housefx::P_JUPITER, housefx::P_LPG};
		static const int kHp[] = {housefx::P_SEM, housefx::P_CLEAN12, housefx::P_CLEAN24, housefx::P_MS20};
		s.p[f][2] = static_cast<float>(hp ? kHp[rng.below(4)] : kFlatLp[rng.below(7)]);
		s.p[f][3] = static_cast<float>(hp ? housefx::FM_HP : housefx::FM_LP);
		if (hp)
			s.p[f][0] = 0.1f + 0.12f * rng.uniform();  // 40 .. 92 Hz: under the kick's body
	}
}

/// (corr2 console, A13, U20) The machines with no sound of their own (a sequencer,
/// a light): DICE has nothing to colour there.
inline bool silentName(const char* name) { return name && (nameIs(name, "SEVE") || nameIs(name, "LUCIOLE")); }
/// (corr2 console, A13, U20) The inserts over 3 % of a core, sound held (cpu.md,
/// finale2_cpu calme_ins: RAT 5.6, 808 5.4, SCREAM 4.8, RAINMAKR 4.2, FUZZ 4.2,
/// FILTER 4.1, FILTER+ 3.9, RE-201 3.7, 2254 3.1): not drawn once Session sees
/// the rack over 70 % (loadmeter::kWarn).
inline bool costly(int f) {
	switch (f) {
		case IFX_RAT: case IFX_808: case IFX_FUZZ: case IFX_RE201: case IFX_FILTER: case IFX_FPLUS:
		case IFX_SCREAM: case IFX_RAIN: case IFX_N2254:
		case IFX_SWEEPSYN: return true;  // (lot 6, effets) 3 to 7 % on a bass and on drums, read in the application (a reading that moves by some percent)
		default: return false;
	}
}
constexpr float kLeanLoad = 0.70f;

/// Draws into the slot shown (s.edit: 0 A, 1 B). Returns the effect. `lean`
/// (corr2 console, A13): the rack is heavy, the costly inserts are not drawn.
inline int dice(InsertState& s, int genre, int role, uint32_t seed, bool lean = false) {
	Rng rng(seed);
	const char* const* a = roleList(role);
	const char* const* b = groupList(groupOf(genre));
	int na = 0, nb = 0;
	while (a[na])
		na++;
	while (b[nb])
		nb++;
	int pick = rng.below(na + nb);
	int f = insertFind(pick < na ? a[pick] : b[pick - na]);
	if (f == IFX_NONE)
		f = IFX_FILTER;
	if (lean && costly(f)) {  // (corr2 console, A13) the next light one on the lists, from the pick on
		int g = IFX_NONE;
		for (int i = 1; i < na + nb && g == IFX_NONE; i++) {
			int j = (pick + i) % (na + nb);
			int h = insertFind(j < na ? a[j] : b[j - na]);
			if (h != IFX_NONE && !costly(h))
				g = h;
		}
		f = g != IFX_NONE ? g : static_cast<int>(IFX_TAPE);
	}
	(s.edit ? s.fx2 : s.fx) = static_cast<uint8_t>(f);
	drawSettings(s, f, role, rng);
	s.editMix() = 0.3f + 0.3f * rng.uniform();
	if (s.edit) {
		// BAND of slot B, half the time: the part of the sound the role colours.
		if (rng.uniform() < 0.5f) {
			static const int kBandFor[kRoles] = {band::B_HI, band::B_LO, band::B_MID, band::B_HI, band::B_HI, band::B_MID};
			int bm = role >= 0 && role < kRoles ? kBandFor[role] : band::B_MID;
			s.band = static_cast<float>(bm);
			s.bandHz = bm == band::B_LO ? band::freqAt(3 + rng.below(6)) : band::freqAt(9 + rng.below(9));
			s.bandOct = rng.uniform() < 0.5f ? 1.f : 2.f;
		}
		else
			s.band = static_cast<float>(band::B_ALL);
	}
	return f;
}

// --- (lot1512 effets) DICE in one family, DICE on a machine's own insert -------------------
// New with a finger on encoder 1 (the INSERT page, Core's or a machine's): an effect
// drawn only in the family encoder 1 shows (the filters, the drives, the spaces...),
// its settings as DICE draws them (near their defaults, the risky ones held low),
// MIX 30-60 %. No effect shown: DICE as before (the role, the style).
/// The effects DICE never draws, in any family: they cut the sound (GATE, HARD GATE,
/// GTR GATE), stop or freeze it (REPEAT, VINYL, SHUFFLE, GLITCH, SPECTRAL), need a voice
/// (VOCODER), scream on their own (LARSEN, SCREAM) or only listen (DE-ESS's LISTEN...).
inline bool diceNever(int f) {
	switch (f) {
		case IFX_NONE: case IFX_GATE: case IFX_HARDGATE: case IFX_GTRGATE: case IFX_REPEAT: case IFX_VINYL: case IFX_SHUFFLE:
		case IFX_GLITCH: case IFX_SPECTRAL: case IFX_VOCODER: case IFX_LARSEN: case IFX_SCREAM: case IFX_PUMP: case IFX_GTRCAB: case IFX_LASTBAR:
		case IFX_CLEANUP:  // for a take, not for a synth
			return true;
		default: return false;
	}
}
/// The effects whose level falls 3 to 7 dB at a MIX of 30-60 % (their wet side cancels
/// the dry or sits far under it: tools/lot1512_effets_probe.cpp `dicefam`): not drawn
/// by family (the roles' lists never had them).
inline bool diceLoses(int f) {
	switch (f) {
		case IFX_WAH: case IFX_RING: case IFX_BODE: case IFX_RADIO: case IFX_ENSEMBLE: case IFX_AMP: case IFX_SHERMAN: case IFX_VOWEL: return true;
		default: return false;
	}
}
/// The effects of family `fam` DICE may draw (into `out`, at most IFX_COUNT), the
/// costly ones left out when `lean`, `avoid` and `avoid2` (what the slots hold) too
/// while another one is there.
inline int familyList(int fam, bool lean, int avoid, int avoid2, uint8_t* out) {
	int n = 0;
	for (int pass = 0; pass < 2 && n == 0; pass++)
		for (int f = 1; f < IFX_COUNT; f++)
			if (kInsertSpecs[f].family == fam && !diceNever(f) && !diceLoses(f) && !(lean && costly(f)) && (pass == 1 || (f != avoid && f != avoid2)))
				out[n++] = static_cast<uint8_t>(f);
	return n;
}
/// Draws into the slot shown an effect of family `fam` (IFAM_NONE or a family with
/// nothing to draw: dice() as before). Returns the effect.
inline int diceFamily(InsertState& s, int fam, int genre, int role, uint32_t seed, bool lean = false) {
	uint8_t list[IFX_COUNT];
	const int n = fam > IFAM_NONE && fam < IFAM_COUNT ? familyList(fam, lean, s.fx, s.fx2, list) : 0;
	if (n == 0)
		return dice(s, genre, role, seed, lean);
	Rng rng(seed ^ 0xFA111E5u);
	const int f = list[rng.below(n)];
	(s.edit ? s.fx2 : s.fx) = static_cast<uint8_t>(f);
	drawSettings(s, f, role, rng);
	s.editMix() = 0.3f + 0.3f * rng.uniform();
	if (s.edit)
		s.band = static_cast<float>(band::B_ALL);  // a family asked: the whole sound
	return f;
}
/// The family encoder 1 shows on the slot shown (IFAM_NONE: no effect there).
inline int shownFamily(const InsertState& s) { return insertSpec(s.edit ? s.fx2 : s.fx).family; }

// --- CHAINS ---------------------------------------------------------------------------------
enum ChainKind { CH_VOICE, CH_GUITAR, kChains };
constexpr const char* kChainNames[kChains] = {"VOICE", "GUITAR"};
/// What a chain asks of the channel besides its insert (Core applies it).
struct Chain {
	float stripFilter = 0.f;  // clairiere::Settings::filter (0.2: HP 100 Hz)
	float stripComp = 0.f;    // its COMP knob
	float gateDb = -80.f;     // its GATE's THRESH (-80: off)
	float sendA = 0.f;        // the channel's send A
};
/// Fills the insert (A and B) and returns the rest. `echoB`: VOICE with an echo
/// in B in place of PITCH TUNE.
inline Chain chain(InsertState& s, int kind, bool echoB = false) {
	Chain c;
	s.pos = INS_PRE;
	s.band = static_cast<float>(band::B_ALL);
	s.edit = 0;
	if (kind == CH_VOICE) {
		s.fx = static_cast<uint8_t>(IFX_DEESS);
		s.mix = 1.f;
		for (int k = 0; k < kInsertSpecs[IFX_DEESS].count; k++)
			s.p[IFX_DEESS][k] = kInsertSpecs[IFX_DEESS].p[k].def;
		if (echoB) {
			s.fx2 = static_cast<uint8_t>(IFX_DM2);
			s.mix2 = 0.22f;  // (corr2 console, A9) a short echo under the voice, its defaults
			for (int k = 0; k < kInsertSpecs[IFX_DM2].count; k++)
				s.p[IFX_DM2][k] = kInsertSpecs[IFX_DM2].p[k].def;
			s.p[IFX_DM2][0] = 0.3f;   // RATE: short
			s.p[IFX_DM2][1] = 0.25f;  // INTENSITY: two or three repeats
		}
		else {
			s.fx2 = static_cast<uint8_t>(IFX_PITCH);
			s.p[IFX_PITCH][0] = 3.f;  // MODE TUNE
			s.mix2 = 1.f;
		}
		c.stripFilter = 0.2f;  // the 9067's HP 100 Hz
		c.stripComp = 0.35f;
		c.sendA = 0.15f;
	}
	else {
		s.fx = static_cast<uint8_t>(IFX_GTRAMP);
		s.mix = 1.f;
		for (int k = 0; k < kInsertSpecs[IFX_GTRAMP].count; k++)
			s.p[IFX_GTRAMP][k] = kInsertSpecs[IFX_GTRAMP].p[k].def;
		s.fx2 = static_cast<uint8_t>(IFX_RE201);
		s.mix2 = 0.3f;
		c.gateDb = -55.f;
		c.sendA = 0.15f;
	}
	return c;
}

/// (corr2 console, A9, U13 / U14) Shift + New again and again on a channel: VOICE
/// (DE-ESS, a short echo in B: no delay for the singer, PITCH TUNE was +30 ms and
/// -6 dB), VOICE + TUNE (the autotune in B: +30 ms, said), GUITAR, then VOICE again.
enum ChainStep { CS_VOICE, CS_TUNE, CS_GUITAR, kChainSteps };
constexpr const char* kChainStepNames[kChainSteps] = {"VOICE", "VOICE+TUNE", "GUITAR"};
constexpr const char* kChainStepAgain[kChainSteps] = {"TUNE", "GUITAR", "VOICE"};
inline Chain chainStep(InsertState& s, int step) {
	step = step < 0 || step >= kChainSteps ? CS_VOICE : step;
	return step == CS_GUITAR ? chain(s, CH_GUITAR) : chain(s, CH_VOICE, step == CS_VOICE);
}

}  // namespace insdice
}  // namespace core
