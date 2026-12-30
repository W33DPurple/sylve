#pragma once
// FORÊT — the factory kits, each with its pattern. Pure C++17.
//
// The first eight were written for the owner's music: forest psytrance and
// psychill at 145 bpm (rolling kick, off-beat hats, organic percussion,
// strange textures); step 2 gave them high passes on the hats, sends, the
// duck of the bass-like tracks, without changing their character. Then other
// styles (step 2): TECHNO, HOUSE, DNB, DUBTECH (dub techno), ELECTRO
// (electro / hip-hop), AMBIENT (downtempo), MINIMAL, and INIT (eight plain
// 808 voices, nothing written). Then the ACOUSTIC family's (Acoustic.hpp),
// after INIT so that the numbers saved in patches keep their kit: ORIENT
// (darbuka, riqq, bendir), HANDPAN (the hang in Core's scale), RITUEL (bowls,
// udu, shakers) and MIXTE (a forest psy kick and clap under hand drums).
// A kit is the sound of the eight tracks
// (their params, step 2 included, their names, the alternate sound of each)
// and the machine's step-2 block (echo, reverb, glue, tape, side chain); its
// pattern the steps. Browse loads both (kit + pattern into the pattern on the
// pads) or the sound alone.
#include "Pattern.hpp"
#include "Gen.hpp"  // (v9 gen browse) the DUBSTEP kit: its pattern written by GEN
#include "../../core/Insert.hpp"  // (lot 0812) the insert a kit brings (KitSound::Ins)
#include "../../core/DuckLaw.hpp"

#include <initializer_list>
#include <utility>

namespace foret {

constexpr int kKits = 101;  // (lot 2512) + the seven of the world (KitsMonde.hpp), then twenty-six drum boxes (KitsBoites.hpp)
// (was 68)  // (lot 2412) + the twelve of the drum boxes (KitsBoites.hpp)
// (was 56)  // (lot 0812D mental) + MENTAL, ACIDCORE (KitsMental.hpp); (lot 0312, percus) + SIMMONS, DRUMSYN (KitsSds.hpp); (v9 gen browse) + DUBSTEP (GEN's style that had no kit); (v4 balayage) + INDUS; (v2 styles rythme) + TRIBE, GABBER, RUMBLE, FULLON, DARKPSY, HITECH, DOWNTMPO (KitsRythme.hpp)
// (was 43)  // (SONS4) + ACOUSTIC, JAZZ, LATIN, ORCHESTRA, WORLD (KitsPerc.hpp); (reana3) + HARDSTYL, BAZAAR, BATUCADA, TURNTBL (KitsPerc2.hpp); (v2 moteurs) + FREETEK, DFAM (KitsPerc3.hpp)

/// The sound of a kit and its names: what a load writes besides the pattern.
struct KitSound {
	float params[kParams];
	char names[kTracks][9];
	uint64_t altMask[kTracks];
	float alt[kTracks][kLockParams];
	/// (v2 styles rythme) The TYPE of DRIVE of each track (core/Drive.hpp: its
	/// insert state's `drive`; 0 = SOFT, every kit of before).
	uint8_t drive[kTracks];
	/// (lot 0812) The insert a kit brings on a track (slot A, PRE): its effect
	/// (core::InsertFx; IFX_NONE = none, every kit of before), its MIX and up
	/// to four of its settings (index, value). loadKit puts it in.
	struct Ins {
		uint8_t fx;
		float mix;
		uint8_t n;
		uint8_t k[4];
		float v[4];
	};
	Ins ins[kTracks];

	KitSound() {
		for (int i = 0; i < kParams; i++)
			params[i] = paramDefault(i);
		for (int t = 0; t < kTracks; t++) {
			std::snprintf(names[t], sizeof(names[t]), "TRACK %d", t + 1);
			altMask[t] = 0;
			for (float& a : alt[t])
				a = 0.f;
			drive[t] = 0;
			ins[t] = Ins{core::IFX_NONE, 1.f, 0, {0, 0, 0, 0}, {0.f, 0.f, 0.f, 0.f}};
		}
		params[P_MASTER] = 0.8f;
		params[P_MORPH] = 0.f;
		params[P_ENERGY] = 0.5f;
	}
};

/// Writes a kit: one call per thing, in the order one would set it by hand.
struct KitWriter {
	KitSound& k;
	Pattern& p;
	using Ctl = std::initializer_list<std::pair<int, float>>;

	/// Track `t` plays `instrument` (lib::Instrument, or acousticInstrument()), its controls at the
	/// library's defaults, then `ctl` (TrackParam, value).
	KitWriter& sound(int t, const char* name, int instrument, float level, float pan, Ctl ctl = {}) {
		std::snprintf(k.names[t], sizeof(k.names[t]), "%s", name);
		const lib::InstrumentInfo& info = infoOf(instrument);
		for (int i = 0; i < lib::kControls; i++)
			k.params[trackParam(t, controlParam(i))] = info.init[i];
		k.params[trackParam(t, TP_VOICE)] = static_cast<float>(instrument - 1);
		k.params[trackParam(t, TP_LEVEL)] = level;
		k.params[trackParam(t, TP_PAN)] = pan;
		for (const auto& c : ctl)
			k.params[trackParam(t, c.first)] = c.second;
		k.params[trackParam(t, TP_DECAY)] = decay909(instrument - 1, k.params[trackParam(t, TP_DECAY)]);  // written before 28/12
		return *this;
	}
	/// The step-2 sound of track `t`: (TrackFx, value).
	KitWriter& fx(int t, Ctl ctl) {
		for (const auto& c : ctl)
			k.params[fxParam(t, c.first)] = c.first == TF_DUCK ? core::duckKnobOf(c.second) : c.second;  // (lot22) as deep as it was written
		return *this;
	}
	/// The machine's own: the master bus, the side chain (MachineParam, value).
	KitWriter& machine(Ctl ctl) {
		for (const auto& c : ctl)
			k.params[c.first] = c.first == M_FX_DUCK ? core::duckKnobOf(c.second) : c.second;
		return *this;
	}
	/// (v2 styles rythme) The TYPE of DRIVE of track `t` (core::drive::Type).
	KitWriter& drive(int t, int type) {
		k.drive[t] = static_cast<uint8_t>(type);
		return *this;
	}
	/// (lot 0812) The insert of track `t`: effect `fx` in slot A at `mix`, then
	/// `ctl` (the effect's setting, value), four at most.
	KitWriter& insert(int t, int fx, float mix, Ctl ctl = {}) {
		KitSound::Ins& in = k.ins[t];
		in.fx = static_cast<uint8_t>(fx);
		in.mix = mix;
		in.n = 0;
		for (const auto& c : ctl)
			if (in.n < 4) {
				in.k[in.n] = static_cast<uint8_t>(c.first);
				in.v[in.n] = c.second;
				in.n++;
			}
		return *this;
	}
	/// The alternate sound of the track: what its upper pad in Play locks
	/// (sound params: TrackParam, or soundFx(TrackFx)).
	KitWriter& alt(int t, Ctl ctl) {
		for (const auto& c : ctl) {
			k.alt[t][c.first] = c.second;
			k.altMask[t] |= 1ull << c.first;
		}
		return *this;
	}
	/// The steps, one character each: X 127, x 100, o 64, - 40, '.' nothing.
	/// The length of the string is the length of the track.
	KitWriter& steps(int t, const char* s) {
		Track& tr = p.track[t];
		int n = static_cast<int>(std::strlen(s));
		tr.length = static_cast<uint8_t>(n < 1 ? 1 : (n > kSteps ? kSteps : n));
		for (int i = 0; i < tr.length; i++) {
			Step& st = tr.steps[i];
			char ch = s[i];
			st.on = ch == 'X' || ch == 'x' || ch == 'o' || ch == '-';
			st.vel = ch == 'X' ? 127 : ch == 'x' ? 100 : ch == 'o' ? 64 : 40;
		}
		return *this;
	}
	KitWriter& euclid(int t, int length, int pulses, int rotate, int vel = 100) {
		Track& tr = p.track[t];
		tr.length = static_cast<uint8_t>(length);
		tr.pulses = static_cast<uint8_t>(pulses);
		tr.rotate = static_cast<uint8_t>(rotate);
		for (int i = 0; i < length; i++)
			tr.steps[i].vel = static_cast<uint8_t>(vel);
		tr.generate();
		return *this;
	}
	Step& at(int t, int i) { return p.track[t].steps[i]; }
	KitWriter& cond(int t, int i, int c) {
		at(t, i).cond = static_cast<uint8_t>(c);
		return *this;
	}
	KitWriter& prob(int t, int i, int percent) {
		at(t, i).prob = static_cast<uint8_t>(percent);
		return *this;
	}
	/// The same probability on every step of the track that has velocity `vel` or less.
	KitWriter& probBelow(int t, int vel, int percent) {
		for (int i = 0; i < p.track[t].length; i++)
			if (at(t, i).on && at(t, i).vel <= vel)
				at(t, i).prob = static_cast<uint8_t>(percent);
		return *this;
	}
	KitWriter& ratchet(int t, int i, int r) {
		at(t, i).ratchet = static_cast<uint8_t>(r);
		return *this;
	}
	KitWriter& micro(int t, int i, int m) {
		at(t, i).micro = static_cast<int8_t>(m);
		return *this;
	}
	/// Every other sixteenth of the track late by `m` / 24 of a step: a groove of its own.
	KitWriter& late(int t, int m) {
		for (int i = 1; i < p.track[t].length; i += 2)
			if (at(t, i).on)
				at(t, i).micro = static_cast<int8_t>(m);
		return *this;
	}
	KitWriter& lock(int t, int i, int param, float v) {
		at(t, i).setLock(param, param == TP_DECAY ? decay909(static_cast<int>(std::lround(k.params[trackParam(t, TP_VOICE)])), v) : v);
		return *this;
	}
	KitWriter& on(int t, int i, int vel) {
		at(t, i).on = 1;
		at(t, i).vel = static_cast<uint8_t>(vel);
		return *this;
	}
};

inline const char* kitName(int i) {
	static const char* const names[kKits] = {"FOREST", "PSYCHILL", "NIGHT", "ORGANIC", "MICRO", "DUB", "GLITCH", "TRIBAL",
	                                         "TECHNO", "HOUSE", "DNB", "DUBTECH", "ELECTRO", "AMBIENT", "MINIMAL", "INIT",
	                                         "ORIENT", "HANDPAN", "RITUEL", "MIXTE",
	                                         "TRANCE", "HARDTECH", "ACID", "DISCO", "AFRO", "JUNGLE", "BREAKS", "GARAGE",
	                                         "TRAP", "DEMBOW", "BOOMBAP", "LOFI",
	                                         "ACOUSTIC", "JAZZ", "LATIN", "ORCHSTRA", "WORLD",
	                                         "HARDSTYL", "BAZAAR", "BATUCADA", "TURNTBL",  // (reana3)
	                                         "FREETEK", "DFAM",  // (v2 moteurs)
	                                         "TRIBE", "GABBER", "RUMBLE", "FULLON", "DARKPSY", "HITECH", "DOWNTMPO",  // (v2 styles rythme)
	                                         "INDUS",  // (v4 balayage)
	                                         "DUBSTEP",  // (v9 gen browse)
	                                         "SIMMONS", "DRUMSYN",  // (lot 0312, percus)
	                                         "MENTAL", "ACIDCORE",  // (lot 0812D mental)
	                                         "VERMONA", "MINIPOPS", "ER-1", "DR-110", "PULSAR23", "KPR-77", "TECHSTAR", "MACHDRUM", "RYTM", "NORDDRUM", "VOLCA K", "VOLCA B",
	                                         "INDIA", "AFRICA", "DESERT", "CAPOEIRA", "CARIBE", "TAIKO", "BRUSHES",  // (lot 2512)
	                                         "XBASE", "PERKONS", "PLUMBUTT", "HARDCORE", "DMX",
	                                         "TUBES", "BENT", "MOUTH", "VACTROL", "MESH", "MOTORS", "WATER", "GLASS", "PAPER", "WIRES", "PHONE", "RADIO", "FAUNA", "PALMAS",
	                                         "DISCO BX", "LARSEN", "PREPARED", "SCRAP", "GATED", "SWARM", "TR-707"};  // (lot 2512); (lot 2612) the six before the last; (28/12) TR-707
	return names[i < 0 ? 0 : (i >= kKits ? kKits - 1 : i)];
}

/// Browse shows the kits by style, four pages of eight (2026-11-02; before,
/// in the order they were written, and only the first page was named). The
/// numbers saved in patches stay the indices of factoryKit().
constexpr int kKitPages = 7;  // (reana3) + the second block; (v2 styles rythme) + HARD / PSY
constexpr const char* kKitPageNames[kKitPages] = {"PSY / TRANCE", "TECHNO / HOUSE", "BREAKS / BASS", "CALM / WORLD", "PERCUSSION", "PERCUSSION 2", "HARD / PSY"};
constexpr int kKitOrder[kKits] = {
	0, 1, 2, 3, 4, 6, 7, 20,         // FOREST PSYCHILL NIGHT ORGANIC MICRO GLITCH TRIBAL TRANCE
	8, 21, 14, 11, 22, 9, 23, 24,    // TECHNO HARDTECH MINIMAL DUBTECH ACID HOUSE DISCO AFRO
	10, 25, 26, 27, 12, 28, 29, 30,  // DNB JUNGLE BREAKS GARAGE ELECTRO TRAP DEMBOW BOOMBAP
	5, 13, 31, 16, 17, 18, 19, 15,   // DUB AMBIENT LOFI ORIENT HANDPAN RITUEL MIXTE INIT
	32, 33, 34, 35, 36,              // (SONS4) ACOUSTIC JAZZ LATIN ORCHSTRA WORLD
	37, 38, 39, 40,                  // (reana3) HARDSTYL BAZAAR BATUCADA TURNTBL
	41, 42,                          // (v2 moteurs) FREETEK DFAM
	43, 44, 45, 46, 47, 48, 49,      // (v2 styles rythme) TRIBE GABBER RUMBLE FULLON DARKPSY HITECH DOWNTMPO
	50,                              // (v4 balayage) INDUS
	51,                              // (v9 gen browse) DUBSTEP
	52, 53,                          // (lot 0312, percus) SIMMONS DRUMSYN
	54, 55,                          // (lot 0812D mental) MENTAL ACIDCORE
	56, 57, 58, 59, 60, 61, 62,      // (lot 2412) VERMONA MINIPOPS ER-1 DR-110 PULSAR23 KPR-77 TECHSTAR
	63, 64, 65, 66, 67,              // MACHDRUM RYTM NORDDRUM VOLCA K, VOLCA B
	68, 69, 70, 71, 72, 73, 74,      // (lot 2512) INDIA AFRICA DESERT CAPOEIRA CARIBE TAIKO BRUSHES
	75, 76, 77, 78, 79,              // (lot 2512) XBASE PERKONS PLUMBUTT HARDCORE DMX
	80, 81, 82, 83, 84, 85,          // (lot 2512c) TUBES BENT MOUTH VACTROL MESH MOTORS
	86, 87, 88, 89, 90, 91, 92, 93,  // (lot 2512d) WATER GLASS PAPER WIRES PHONE RADIO FAUNA PALMAS
	94, 95, 96, 97, 98, 99,          // (lot 2612) DISCO BX LARSEN PREPARED SCRAP GATED SWARM
	100,                             // (28/12) TR-707
};
/// (v2 styles rythme) Some kits by name (GenSound.hpp kStyleKits): their indices.
constexpr int kKitForest = 0, kKitPsychill = 1, kKitNight = 2, kKitDub = 5, kKitGlitch = 6, kKitTechno = 8, kKitAmbient = 13,
              kKitHandpan = 17, kKitTrance = 20, kKitHardtech = 21, kKitLofi = 31, kKitHardstyl = 37, kKitFreetek = 41,
              kKitTribe = 43, kKitGabber = 44, kKitRumble = 45, kKitFullon = 46, kKitDarkpsy = 47, kKitHitech = 48, kKitDowntempo = 49,
              kKitIndus = 50, kKitTribal = 7, kKitMixte = 19;  // (v4 balayage)
/// (v9 gen browse) The kit of GEN's DUBSTEP: TRAP's sound retouched, a pattern GEN wrote.
constexpr int kKitDubstep = 51;
/// (lot 0312, percus) The kits of the drum synthesizers (KitsSds.hpp), and DFAM's.
constexpr int kKitSimmons = 52, kKitDrumsyn = 53, kKitDfam = 42;
/// (lot 0812D mental) The kits of the acid of the free party (KitsMental.hpp).
constexpr int kKitMental = 54, kKitAcidcore = 55;
/// (lot 2412) The kits of the drum boxes (KitsBoites.hpp).
constexpr int kKitVermona = 56, kKitMinipops = 57, kKitEr1 = 58, kKitDr110 = 59, kKitPulsar = 60, kKitKpr = 61, kKitTechstar = 62,
              kKitMachdrum = 63, kKitRytm = 64, kKitNord = 65, kKitVolcaK = 66, kKitVolcaB = 67,
              kKitXbase = 75, kKitPerkons = 76, kKitPlumbutt = 77, kKitHardcore = 78, kKitDmx = 79,  // (lot 2512)
              kKitTubes = 80, kKitBent = 81, kKitMouth = 82, kKitVactrol = 83, kKitMesh = 84, kKitMotors = 85,  // (lot 2512c)
              kKitWater = 86, kKitGlass = 87, kKitPaper = 88, kKitWires = 89, kKitPhone = 90, kKitRadio = 91, kKitFauna = 92, kKitPalmas = 93,  // (lot 2512d)
              kKitDiscoBox = 94, kKitLarsen = 95, kKitPrepared = 96, kKitScrap = 97, kKitGated = 98, kKitSwarm = 99,  // (lot 2612)
              kKitTr707 = 100;  // (28/12)
/// (v6) The kits the sixteen styles of before draw from (GenSound.hpp kStyleKits).
constexpr int kKitOrganic = 3, kKitHouse = 9, kKitDnb = 10, kKitDubtech = 11, kKitElectro = 12, kKitOrient = 16, kKitRituel = 18,
              kKitAcid = 22, kKitDisco = 23, kKitAfro = 24, kKitJungle = 25, kKitBreaks = 26, kKitGarage = 27, kKitTrap = 28,
              kKitDembow = 29, kKitBoombap = 30, kKitAcoustic = 32, kKitJazz = 33, kKitLatin = 34, kKitBatucada = 39;
/// Where kit `kit` is in Browse's order.
inline int kitBrowsePlace(int kit) {
	for (int i = 0; i < kKits; i++)
		if (kKitOrder[i] == kit)
			return i;
	return 0;
}

}  // namespace foret
#include "KitsPerc.hpp"  // (SONS4) the kits of the PERCUSSION block
#include "KitsPerc2.hpp"  // (reana3) the kits of the second block
#include "KitsPerc3.hpp"  // (v2 moteurs) the kits of the third block
#include "KitsRythme.hpp"  // (v2 styles rythme) the kits of the hard, psy and chill styles
#include "KitsSds.hpp"  // (lot 0312, percus) the kits of the drum synthesizers
#include "KitsMental.hpp"  // (lot 0812D mental) MENTAL, ACIDCORE
#include "KitsBoites.hpp"  // (lot 2412) the drum boxes
#include "KitsMonde.hpp"  // (lot 2512) the percussion of the world
namespace foret {
static_assert(kLateKitFirst == kMondeKitFirst + kMondeKits && kLateKitFirst + kLateKits == kKits, "the kits in their order");

/// The kick of a kit: the track its side chain comes from (SC Trk, track 1
/// in every factory kit). FORET publishes this track's steps (KickPattern).
inline int kitKickTrack(const KitSound& k) { return clampInt(static_cast<long>(std::lround(k.params[M_SC_TRACK])), 0, kTracks - 1); }

/// Kit `index` and its pattern.
/// (2026-11-17, crash test) dB added to each factory kit's LEVELs (kits.txt of the crash test, -16.5..-13 LUFS kept, boosts at most +3 dB).
inline constexpr float kKitTrimDb[kKits] = {
    0.f, 0.2f, 2.6f, 2.3f, 1.1f, 0.f, 0.f, 0.f,      // FOREST PSYCHILL NIGHT ORGANIC MICRO DUB GLITCH TRIBAL
    0.1f, 0.8f, 0.1f, -1.7f, -2.7f, 3.f, 3.f, 0.f,   // TECHNO HOUSE DNB DUBTECH ELECTRO AMBIENT MINIMAL INIT
    3.f, 0.f, 1.5f, 0.f, 0.1f, -2.1f, 0.f, 0.f,      // ORIENT HANDPAN RITUEL MIXTE TRANCE HARDTECH ACID DISCO
    1.6f, 0.f, 2.1f, 2.1f, -2.8f, 0.f, 0.f, 0.f,     // AFRO JUNGLE BREAKS GARAGE TRAP DEMBOW BOOMBAP LOFI
    // (2026-11-18, fix2) The kits of the PERCUSSION block, measured the same
    // way (3 to 9 LU under the others before); their LEVELs stop at 1.
    4.5f, 6.5f, 8.f, 3.f, 6.f,                      // ACOUSTIC JAZZ LATIN ORCHSTRA WORLD
    // (reana3) measured the same way (-17.1, -22.3, -21.8, -20.8 LUFS before), towards -16.5
    1.f, 5.5f, 5.3f, 4.3f,                          // HARDSTYL BAZAAR BATUCADA TURNTBL
    0.f, 0.f,                                       // (v2 moteurs) FREETEK DFAM
    // (v2 styles rythme) measured with their pattern (-11.2, -10.3, -12.2, -14.0, -14.4, -14.2, -12.8 LUFS), towards -14.5
    -4.6f, -5.7f, -2.7f, 0.f, 0.f, 0.f, -1.7f,  // TRIBE GABBER RUMBLE FULLON DARKPSY HITECH DOWNTMPO (the bus glue gives back part of a trim)
    -1.5f,  // (v4 balayage) INDUS (measured with its pattern against TRIBE, GABBER, RUMBLE: +1.4 dB)
    0.f,    // (v9 gen browse) DUBSTEP: TRAP's sound, TRAP's trim already in it (factoryKit of TRAP)
    0.f, 0.f,  // (lot 0312, percus) SIMMONS DRUMSYN
    -10.f, -12.f,  // (lot 0812D mental) MENTAL ACIDCORE: measured with their pattern at 190 / 200 (-6.8, -6.7 LUFS at 0: the tail held is a sustained sine; the bus glue gives part back), towards GABBER's
    1.8f, 3.f, 1.5f, 1.6f, 3.f, 2.f, 1.7f,
    -2.f, -2.5f, 3.5f, -2.5f, 0.f,
    3.f, 0.f, 1.5f, 2.2f, 2.5f, 2.3f, 6.f,  // (lot 2512) INDIA AFRICA DESERT CAPOEIRA CARIBE TAIKO BRUSHES (tests/moteurs/foret_monde.cpp)
    0.8f, -1.f, 4.5f, -1.f, 2.f,  // (lot 2512) XBASE PERKONS PLUMBUTT HARDCORE DMX (tests/moteurs/foret_boites.cpp)
    2.f, 0.7f, 1.2f, 0.5f, 1.1f, 2.1f,  // (lot 2512c) TUBES BENT MOUTH VACTROL MESH MOTORS (the same bench)
    1.2f, 0.8f, 2.4f, 1.7f, 0.8f, 1.3f, 1.4f, 2.5f,  // (lot 2512d) WATER GLASS PAPER WIRES PHONE RADIO FAUNA PALMAS
    0.f, -2.3f, 4.5f, -1.9f, 0.f, 0.f,  // (lot 2612) DISCO BX LARSEN PREPARED SCRAP GATED SWARM (the same bench)
    0.f};  // (28/12) TR-707 (not measured yet)
    // (lot 2412) the line before those two: VERMONA MINIPOPS ER-1 DR-110 PULSAR23 KPR-77 TECHSTAR; MACHDRUM RYTM NORDDRUM VOLCA K, VOLCA B (tests/moteurs/foret_boites.cpp)
inline void kitTrim(int index, KitSound& k);
inline void factoryKit(int index, KitSound& k, Pattern& p);
/// (v9 gen browse) DUBSTEP, GEN's style that had no kit in Browse, made "by
/// GEN + a hand": TRAP's sound (the 808 boom, the clap and the snare, the hats
/// at 140), the boom longer and the snare's room bigger, and a pattern GEN
/// wrote in DUBSTEP (half time: the kick on 1, the snare on 3, much air) with
/// a fixed seed, two bars. Pure: the same kit every time.
inline void dubstepKit(KitSound& k, Pattern& p) {
	factoryKit(kKitTrap, k, p);
	KitWriter w{k, p};
	std::snprintf(k.names[0], sizeof(k.names[0]), "%s", "SUB");
	k.params[trackParam(0, TP_DECAY)] = 0.95f;  // the boom held under the half time
	w.fx(1, {{TF_VERB, 0.35f}});                // the clap and the snare in a bigger room
	w.fx(2, {{TF_VERB, 0.3f}});
	w.fx(7, {{TF_ECHO, 0.5f}});
	w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.5f}, {M_VERB_SIZE, 0.5f}});
	int voices[kTracks], roles[kTracks];
	for (int t = 0; t < kTracks; t++)
		voices[t] = static_cast<int>(std::lround(k.params[trackParam(t, TP_VOICE)]));
	genRoles(voices, kitKickTrack(k), roles);
	GenSettings g;
	g.style = GS_DUBSTEP;
	g.density = 0.5f;
	g.ghosts = 0.25f;
	g.fills = 0.3f;
	g.complex = 0.3f;
	g.seed = 0x0D0B57E9u;
	g.wide = false;  // (lot 2012 sforet) the kit's pattern as it was written
	uint8_t emode[kTracks];
	for (int t = 0; t < kTracks; t++)
		emode[t] = p.track[t].emode;
	generate(p, roles, g, 32);
	resolveHats(p, roles, 0, (1u << 3) | (1u << 4));  // TRAP's two hats
	for (int t = 0; t < kTracks; t++)
		p.track[t].emode = emode[t];
}
inline void factoryKit(int index, KitSound& k, Pattern& p) {
	using namespace lib;
	k = KitSound();
	p.clear();
	KitWriter w{k, p};
	if (index >= kPercKitFirst && index < kPercKitFirst + kPercKits) {  // (SONS4)
		percKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);  // (fix2) they had none
		return;
	}
	if (index >= kPerc3KitFirst && index < kPerc3KitFirst + kPerc3Kits) {  // (v2 moteurs)
		perc3Kit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if (index >= kRythmeKitFirst && index < kRythmeKitFirst + kRythmeKits) {  // (v2 styles rythme)
		rythmeKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if (index >= kMentalKitFirst && index < kMentalKitFirst + kMentalKits) {  // (lot 0812D mental)
		mentalKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if ((index >= kBoitesKitFirst && index < kBoitesKitFirst + kBoitesKits) || (index >= kLateKitFirst && index < kLateKitFirst + kLateKits)) {  // (lot 2412)
		boitesKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if (index >= kMondeKitFirst && index < kMondeKitFirst + kMondeKits) {  // (lot 2512)
		mondeKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if (index >= kSdsKitFirst && index < kSdsKitFirst + kSdsKits) {  // (lot 0312, percus)
		sdsKit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	if (index == kKitDubstep) {  // (v9 gen browse)
		dubstepKit(k, p);
		return;
	}
	if (index >= kPerc2KitFirst && index < kPerc2KitFirst + kPerc2Kits) {  // (reana3)
		perc2Kit(index, w);
		p.track[kitKickTrack(k)].emode = EM_OFF;
		kitTrim(index, k);
		return;
	}
	switch (index) {
		default:
		case 0:  // FOREST: forest psy at 145. A tight rolling kick, off-beat open hat,
			// 16ths of closed hat that breathe, a wood block in 12 against the 16,
			// claves on a Euclid of 5, a shaker played late, and a zap at the end of every 8 bars.
			// (final) DECAY 0.47 -> 0.38: the kick falls 26 dB before the next
			// beat at 125 bpm (22 dB at 145; it was 16 / 13), the sub free for
			// the bass between the beats. A patch that loaded it keeps its own.
			w.sound(0, "KICK", ISYN_DRUM, 0.86f, 0.5f,
			        {{TP_TUNE, 0.27f}, {TP_DECAY, 0.38f}, {TP_C1, 0.55f}, {TP_C2, 0.f}, {TP_X1, 0.36f}, {TP_X2, 0.35f},
			         {TP_X3, 0.72f}, {TP_X4, 0.5f}, {TP_X5, 0.25f}, {TP_X6, 0.45f}});
			w.sound(1, "CLAP", I909_CP, 0.62f, 0.46f, {{TP_DECAY, 0.42f}});
			w.sound(2, "HAT C", I808_CH, 0.5f, 0.58f, {{TP_TUNE, 0.62f}, {TP_DECAY, 0.3f}, {TP_C1, 0.72f}});
			w.sound(3, "HAT O", I808_OH, 0.5f, 0.42f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.38f}, {TP_C1, 0.66f}});
			w.sound(4, "WOOD", ISYN_FM, 0.52f, 0.3f,
			        {{TP_TUNE, 0.77f}, {TP_DECAY, 0.3f}, {TP_C1, 0.35f}, {TP_C2, 0.52f}, {TP_X1, 0.1f}, {TP_X2, 0.2f}, {TP_X3, 0.f}, {TP_X4, 0.2f}});
			w.sound(5, "CLAVE", I78_CL, 0.42f, 0.72f, {{TP_TUNE, 0.42f}});
			w.sound(6, "SHAKER", I78_MA, 0.5f, 0.62f, {{TP_DECAY, 0.55f}});
			w.sound(7, "ZAP", ISYN_FM, 0.4f, 0.5f,
			        {{TP_TUNE, 0.55f}, {TP_DECAY, 0.45f}, {TP_C1, 0.7f}, {TP_C2, 0.8f}, {TP_X1, 0.9f}, {TP_X2, 0.55f}, {TP_X3, 0.4f}, {TP_X4, 0.5f}});
			w.insert(0, core::IFX_TRANSIENT, 1.f, {{sons4::TS_ATTACK, 0.72f}, {sons4::TS_SUSTAIN, 0.5f}});  // (lot 0812) the attack up
			w.alt(0, {{TP_DECAY, 0.62f}, {TP_C1, 0.75f}});
			w.alt(1, {{TP_TUNE, 0.62f}, {TP_DECAY, 0.3f}});
			w.alt(2, {{TP_DECAY, 0.15f}});
			w.alt(3, {{TP_DECAY, 0.7f}});
			w.alt(4, {{TP_TUNE, 0.66f}, {TP_C1, 0.6f}});
			w.alt(5, {{TP_TUNE, 0.6f}});
			w.alt(6, {{TP_DECAY, 0.8f}});
			w.alt(7, {{TP_TUNE, 0.35f}, {TP_X2, 0.8f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").on(1, 15, 64).cond(1, 15, COND_FILL).ratchet(1, 15, 3);
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 80);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "..x..x..x.x.").late(4, 2);
			w.euclid(5, 16, 5, 2, 90);
			w.steps(6, "oxoxoxoxoxoxoxox").late(6, 3).probBelow(6, 64, 85);
			w.steps(7, "................................................................");
			w.on(7, 60, 100).cond(7, 60, ratioCond(2, 2)).ratchet(7, 60, 4);
			w.on(7, 14, 80).cond(7, 14, COND_FILL).ratchet(7, 14, 6);
			// Step 2: the hats thinned by a high pass, the clap and the zap in the
			// space, the wood block in the echo (dotted eighths, the psy delay).
			w.fx(1, {{TF_VERB, 0.22f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.52f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}, {TF_VERB, 0.1f}});
			w.fx(4, {{TF_ECHO, 0.18f}});
			w.fx(7, {{TF_ECHO, 0.4f}, {TF_VERB, 0.25f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.4f}, {M_VERB_SIZE, 0.45f}, {M_GLUE, 0.2f}});
			break;

		case 1:  // PSYCHILL: half-time, spacious. A round 808 kick, rim and tambourine,
			// congas and bongos that talk, a guiro, an FM bell now and then.
			w.sound(0, "KICK", I808_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.55f}, {TP_C1, 0.35f}, {TP_C2, 0.3f}});
			w.sound(1, "RIM", I808_RS, 0.5f, 0.55f, {{TP_TUNE, 0.45f}});
			w.sound(2, "HAT", I606_CH, 0.42f, 0.6f, {{TP_DECAY, 0.4f}});
			w.sound(3, "TAMB", I78_TB, 0.4f, 0.38f, {{TP_DECAY, 0.45f}});
			w.sound(4, "CONGA", I808_LC, 0.55f, 0.3f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.6f}});
			w.sound(5, "BONGO", I78_HB, 0.5f, 0.7f);
			w.sound(6, "GUIRO", I78_GU, 0.42f, 0.25f, {{TP_DECAY, 0.3f}});  // (28/12) the short scrape has its length
			w.sound(7, "BELL", ISYN_FM, 0.36f, 0.62f,
			        {{TP_TUNE, 0.8f}, {TP_DECAY, 0.7f}, {TP_C1, 0.3f}, {TP_C2, 0.85f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.1f}, {TP_X4, 0.6f}});
			w.alt(0, {{TP_DECAY, 0.75f}});
			w.alt(4, {{TP_TUNE, 0.62f}});
			w.alt(5, {{TP_TUNE, 0.3f}});
			w.alt(7, {{TP_TUNE, 0.68f}});
			w.steps(0, "X.........x.....X.......o.......");
			w.steps(1, "........x...............x......o").prob(1, 31, 50);
			w.steps(2, "..o...x...o...x...o...x...o...xo").probBelow(2, 64, 70);
			w.steps(3, "....x.......x.......x.......x.-.");
			w.steps(4, "..x..o....x...o...x..o....x..x..").late(4, 2);
			w.steps(5, "x.....o...x.o.....x...o.").late(5, 3);
			w.steps(6, "............x...............x...").ratchet(6, 12, 2);
			w.steps(7, "x...............................................................")
			    .cond(7, 0, ratioCond(1, 2)).on(7, 40, 80).lock(7, 40, TP_TUNE, 0.68f);
			// Step 2: the rim and the bell in a big room, the bell in the echo, the
			// hat high-passed, the congas ducking a little under the kick.
			w.fx(1, {{TF_VERB, 0.3f}, {TF_ECHO, 0.15f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.fx(4, {{TF_DUCK, 0.25f}, {TF_VERB, 0.1f}});
			w.fx(7, {{TF_ECHO, 0.35f}, {TF_VERB, 0.4f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.5f}, {M_ECHO_TONE, 0.35f}, {M_VERB_SIZE, 0.7f}, {M_VERB_TONE, 0.42f}});
			break;

		case 2:  // NIGHT: dark forest night. A 909 kick under a sub thump, toms that
			// roll, 606 hats, metal from the CR-78, an FM drone hit at the end of 8 bars.
			// (lot 0812) The kick: PSY LONG, the drum synth's kick-bass, DECAY 0.45
			// (-20 dB in about 330 ms), a TRANSIENT on it; was the 909's (TUNE 0.35,
			// DECAY 0.4, P.TIME 0.55, ATTACK 0.6: -20 dB in 55 ms, 14 % under 100 Hz).
			w.sound(0, "KICK", variantNamed("PSY LONG"), 0.85f, 0.5f, {{TP_DECAY, 0.45f}});
			w.insert(0, core::IFX_TRANSIENT, 1.f, {{sons4::TS_ATTACK, 0.72f}, {sons4::TS_SUSTAIN, 0.5f}});
			w.sound(1, "SNARE", I808_SD, 0.5f, 0.48f, {{TP_TUNE, 0.4f}, {TP_C1, 0.3f}, {TP_C2, 0.65f}});
			w.sound(2, "HAT C", I606_CH, 0.48f, 0.6f);
			w.sound(3, "HAT O", I606_OH, 0.44f, 0.4f, {{TP_DECAY, 0.35f}});
			w.sound(4, "TOM LO", I808_LT, 0.58f, 0.35f, {{TP_TUNE, 0.35f}, {TP_DECAY, 0.55f}, {TP_C2, 0.6f}});
			w.sound(5, "TOM MID", I808_MT, 0.55f, 0.65f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.5f}, {TP_C2, 0.6f}});
			w.sound(6, "METAL", I78_MB, 0.36f, 0.7f, {{TP_TUNE, 0.4f}});
			w.sound(7, "DRONE", ISYN_FM, 0.36f, 0.5f,
			        {{TP_TUNE, 0.22f}, {TP_DECAY, 0.92f}, {TP_C1, 0.55f}, {TP_C2, 0.62f}, {TP_X1, 0.3f}, {TP_X2, 0.7f}, {TP_X3, 0.6f}, {TP_X4, 0.9f}});
			w.alt(4, {{TP_TUNE, 0.25f}});
			w.alt(5, {{TP_TUNE, 0.6f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "............x...").on(1, 7, 40).cond(1, 7, ratioCond(2, 2)).on(1, 15, 64).cond(1, 15, COND_FILL).ratchet(1, 15, 4);
			w.steps(2, "x..oxo.ox..oxo.o").probBelow(2, 64, 75);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "...x..x....x..x.......x.....x..x").late(4, 2);
			w.steps(5, ".....x....x.......x.....x.x.....").cond(5, 24, COND_PRE).prob(5, 5, 70);
			w.euclid(6, 13, 4, 1, 80);
			w.steps(7, "................................................................................................................................");
			w.p.track[7].length = 64;
			w.on(7, 0, 110).cond(7, 0, ratioCond(1, 2));
			// Step 2: the drone in the echo and the dark room, the snare's tail,
			// the hats high-passed, a little tape.
			w.fx(1, {{TF_VERB, 0.25f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.48f}});
			w.fx(4, {{TF_VERB, 0.12f}});
			w.fx(7, {{TF_ECHO, 0.3f}, {TF_VERB, 0.45f}, {TF_DUCK, 0.4f}});
			w.machine({{M_ECHO_TIME, 6.f}, {M_ECHO_FBK, 0.55f}, {M_ECHO_TONE, 0.3f}, {M_VERB_SIZE, 0.65f}, {M_VERB_TONE, 0.35f}, {M_TAPE, 0.2f}});
			break;

		case 3:  // ORGANIC: hands on skins. The CR-78 kick, congas and bongos of both
			// machines, claves, maracas, tambourine, the cowbell; nothing is on the grid.
			w.sound(0, "KICK", I78_BD, 0.85f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.6f}});
			w.sound(1, "CONGA H", I808_HC, 0.55f, 0.65f);
			w.sound(2, "CONGA L", I808_LC, 0.58f, 0.35f);
			w.sound(3, "BONGO H", I78_HB, 0.5f, 0.72f);
			w.sound(4, "BONGO L", I78_LB, 0.5f, 0.28f);
			w.sound(5, "CLAVE", I808_CL, 0.4f, 0.55f);
			w.sound(6, "MARACA", I78_MA, 0.48f, 0.45f, {{TP_DECAY, 0.6f}});
			w.sound(7, "BELL", I78_CB, 0.32f, 0.6f, {{TP_TUNE, 0.45f}});
			w.alt(1, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.3f}});
			w.alt(2, {{TP_TUNE, 0.35f}});
			w.alt(3, {{TP_DECAY, 0.25f}});
			w.steps(0, "X.....x...X.....");
			w.steps(1, "..x..x.o..x..x.o").late(1, 2);
			w.steps(2, "x.....x...o...x.").micro(2, 6, -2);
			w.steps(3, "x.ox.o.xx.o.").late(3, 3);
			w.steps(4, "..x...ox...x..o.....x...").late(4, 1);
			w.euclid(5, 16, 7, 0, 80);
			w.steps(6, "xooxooxooxooxoox").late(6, 4).probBelow(6, 64, 80);
			w.steps(7, "x.......x.....o.x.......x...o.o.").cond(7, 30, COND_NOT_FILL).cond(7, 28, COND_FILL);
			// Step 2: the skins in a small room, a touch of glue.
			w.fx(1, {{TF_VERB, 0.12f}});
			w.fx(2, {{TF_VERB, 0.1f}});
			w.fx(7, {{TF_VERB, 0.2f}});
			w.machine({{M_VERB_SIZE, 0.3f}, {M_VERB_TONE, 0.45f}, {M_GLUE, 0.25f}});
			break;

		case 4:  // MICRO: a sparse, swung groove made only of micro-timing and
			// probability: rims, claves and closed hats that lean late or early.
			w.sound(0, "KICK", I808_BD, 0.82f, 0.5f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.4f}, {TP_C1, 0.55f}, {TP_C2, 0.5f}});
			w.sound(1, "RIM", I808_RS, 0.45f, 0.6f);
			w.sound(2, "HAT", I808_CH, 0.46f, 0.55f, {{TP_TUNE, 0.7f}, {TP_C1, 0.8f}});
			w.sound(3, "CLAVE", I78_CL, 0.4f, 0.35f);
			w.sound(4, "SNAP", I909_RS, 0.42f, 0.66f);
			w.sound(5, "PERC", ISYN_FM, 0.44f, 0.3f,
			        {{TP_TUNE, 0.62f}, {TP_DECAY, 0.25f}, {TP_C1, 0.6f}, {TP_C2, 0.3f}, {TP_X1, 0.3f}, {TP_X2, 0.15f}, {TP_X3, 0.f}, {TP_X4, 0.15f}});
			w.sound(6, "SHAKER", I808_MA, 0.4f, 0.7f);
			w.sound(7, "CLAP", I808_CP, 0.46f, 0.45f);
			w.steps(0, "X..x....X.x.....");
			w.steps(1, "....x..o....x.o.").micro(1, 4, 3).micro(1, 7, -4).prob(1, 14, 60);
			w.steps(2, "x.x.x.x.x.x.x.x.").late(2, 0).micro(2, 2, 4).micro(2, 6, 5).micro(2, 10, 4).micro(2, 14, 6);
			w.steps(3, "...x..x..x....x.").micro(3, 3, -3).micro(3, 9, 2);
			w.steps(4, ".......x.......x").prob(4, 7, 50).cond(4, 15, ratioCond(2, 4));
			w.steps(5, "x..o..x..o.x..o.o").late(5, 2).probBelow(5, 64, 65);
			w.steps(6, "ooooooooooooooo").late(6, 4).probBelow(6, 64, 70);
			w.steps(7, "....x.......x..o").cond(7, 15, COND_PRE);
			// Step 2: the hat high-passed, the rim and the perc in a short echo.
			w.fx(1, {{TF_ECHO, 0.2f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.fx(5, {{TF_ECHO, 0.25f}});
			w.machine({{M_ECHO_TIME, 2.f}, {M_ECHO_FBK, 0.35f}, {M_ECHO_TONE, 0.6f}});
			break;

		case 5:  // DUB: psy dub. A long 808 kick, a snare with its tail, rims in
			// ratchets, a cowbell and a tom echoing on the conditions.
			w.sound(0, "KICK", I808_BD, 0.85f, 0.5f, {{TP_TUNE, 0.38f}, {TP_DECAY, 0.7f}, {TP_C1, 0.3f}, {TP_C2, 0.4f}});
			w.sound(1, "SNARE", I78_SD, 0.55f, 0.48f, {{TP_DECAY, 0.75f}, {TP_C1, 0.6f}});
			w.sound(2, "RIM", I808_RS, 0.42f, 0.62f);
			w.sound(3, "HAT", I78_HH, 0.42f, 0.4f, {{TP_DECAY, 0.5f}});
			w.sound(4, "TOM", I909_LT, 0.48f, 0.3f, {{TP_DECAY, 0.65f}});
			w.sound(5, "BELL", I808_CB, 0.3f, 0.7f);
			w.sound(6, "CYMBAL", I606_CY, 0.32f, 0.55f, {{TP_DECAY, 0.7f}});
			w.sound(7, "THUMP", ISYN_DRUM, 0.5f, 0.5f,
			        {{TP_TUNE, 0.2f}, {TP_DECAY, 0.65f}, {TP_C1, 0.3f}, {TP_C2, 0.25f}, {TP_X1, 0.5f}, {TP_X2, 0.1f},
			         {TP_X3, 0.45f}, {TP_X4, 0.2f}, {TP_X5, 0.5f}, {TP_X6, 0.f}});
			w.alt(1, {{TP_DECAY, 0.95f}});
			w.steps(0, "X.......X.......");
			w.steps(1, "........x.......");
			w.steps(2, "...x......x..x..").ratchet(2, 13, 3).cond(2, 13, ratioCond(2, 2));
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "................................x.x.....").cond(4, 32, COND_FIRST).cond(4, 34, COND_NOT_FIRST);
			w.steps(5, "......x.......o.").cond(5, 14, ratioCond(3, 4));
			w.steps(6, "x...............................").cond(6, 0, ratioCond(1, 4));
			w.steps(7, "....x.......x...").prob(7, 4, 40).prob(7, 12, 40);
			// Step 2: dub. The rim and the snare in the echo (dotted eighths, dark,
			// long), the snare's room, the thump ducking under the kick, the
			// returns ducking too, tape on the bus.
			w.fx(1, {{TF_ECHO, 0.3f}, {TF_VERB, 0.35f}});
			w.fx(2, {{TF_ECHO, 0.5f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.fx(5, {{TF_ECHO, 0.35f}});
			w.fx(7, {{TF_DUCK, 0.5f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.55f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.62f}, {M_ECHO_TONE, 0.32f}, {M_VERB_SIZE, 0.6f}, {M_FX_DUCK, 0.3f}, {M_TAPE, 0.3f}});
			break;

		case 6:  // GLITCH: strange textures. FM hits with long index envelopes, drum
			// synth clicks, ratchets of 6 and 8, probabilities everywhere.
			// (lot 0812) The kick: HARDKICK (the drum synth very driven), its own
			// from FOREST's and MIXTE's; was the drum synth (TUNE 0.3, DECAY 0.4,
			// BEND 0.7, NOISE 0, B.TIME 0.3, DRIVE 0.55, TONE 0.6, N.COLOR 0.5,
			// N.DECAY 0.2, SNAP 0.6), a twin of FOREST's.
			w.sound(0, "KICK", variantNamed("HARDKICK"), 0.84f, 0.5f);
			w.sound(1, "CLICK", ISYN_DRUM, 0.45f, 0.6f,
			        {{TP_TUNE, 0.9f}, {TP_DECAY, 0.05f}, {TP_C1, 0.f}, {TP_C2, 0.6f}, {TP_X1, 0.1f}, {TP_X2, 0.8f},
			         {TP_X3, 0.9f}, {TP_X4, 0.9f}, {TP_X5, 0.1f}, {TP_X6, 0.9f}});
			w.sound(2, "TICK", I808_CH, 0.42f, 0.4f, {{TP_TUNE, 0.85f}, {TP_DECAY, 0.1f}, {TP_C1, 0.9f}});
			w.sound(3, "SPARK", ISYN_FM, 0.36f, 0.7f,
			        {{TP_TUNE, 0.9f}, {TP_DECAY, 0.2f}, {TP_C1, 0.9f}, {TP_C2, 0.97f}, {TP_X1, 0.6f}, {TP_X2, 0.1f}, {TP_X3, 0.7f}, {TP_X4, 0.1f}});
			w.sound(4, "GLOOP", ISYN_FM, 0.46f, 0.3f,
			        {{TP_TUNE, 0.45f}, {TP_DECAY, 0.35f}, {TP_C1, 0.5f}, {TP_C2, 0.25f}, {TP_X1, 0.8f}, {TP_X2, 0.4f}, {TP_X3, 0.3f}, {TP_X4, 0.6f}});
			w.sound(5, "METAL", I606_CY, 0.32f, 0.55f, {{TP_TUNE, 0.8f}, {TP_DECAY, 0.2f}});
			w.sound(6, "CLAP", I808_CP, 0.44f, 0.45f, {{TP_C1, 0.8f}});
			w.sound(7, "WARP", ISYN_FM, 0.34f, 0.5f,
			        {{TP_TUNE, 0.3f}, {TP_DECAY, 0.6f}, {TP_C1, 0.8f}, {TP_C2, 0.4f}, {TP_X1, 1.f}, {TP_X2, 0.8f}, {TP_X3, 0.9f}, {TP_X4, 0.8f}});
			w.steps(0, "X...X...X...X..o").prob(0, 15, 40);
			w.steps(1, ".x.....x...x....").ratchet(1, 7, 6).prob(1, 7, 50).ratchet(1, 11, 2);
			w.steps(2, "xxxxxxxxxxxxxxx").probBelow(2, 100, 55).late(2, 2);
			w.steps(3, "......x.........x.....x...").ratchet(3, 16, 8).cond(3, 16, ratioCond(1, 2));
			w.steps(4, "..x....x..x..x.").late(4, 3).lock(4, 7, TP_TUNE, 0.6f).lock(4, 13, TP_TUNE, 0.3f);
			w.euclid(5, 11, 3, 0, 70);
			w.steps(6, "....x.......x...").on(6, 14, 64).cond(6, 14, COND_FILL).ratchet(6, 14, 4);
			w.steps(7, "................................x...............................").cond(7, 32, ratioCond(1, 2));
			// Step 2: the metal crushed, the spark in a fast echo.
			w.fx(3, {{TF_ECHO, 0.3f}});
			w.fx(5, {{TF_BITS, 0.35f}});
			w.fx(7, {{TF_VERB, 0.2f}});
			w.machine({{M_ECHO_TIME, 1.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.6f}});
			break;

		case 7:  // TRIBAL: toms and congas on Euclids of 3, 5 and 7 over different
			// lengths, a big 808 kick, a rim on the polymeter.
			w.sound(0, "KICK", I808_BD, 0.85f, 0.5f, {{TP_TUNE, 0.44f}, {TP_DECAY, 0.5f}, {TP_C1, 0.45f}, {TP_C2, 0.45f}});
			w.sound(1, "TOM LO", I909_LT, 0.55f, 0.32f, {{TP_TUNE, 0.4f}});
			w.sound(2, "TOM HI", I909_HT, 0.5f, 0.68f, {{TP_TUNE, 0.45f}});
			w.sound(3, "CONGA", I808_MC, 0.52f, 0.42f);
			w.sound(4, "BONGO", I78_HB, 0.46f, 0.6f);
			w.sound(5, "RIM", I808_RS, 0.4f, 0.5f);
			w.sound(6, "SHAKER", I78_MA, 0.44f, 0.4f);
			w.sound(7, "CYMBAL", I808_CY, 0.28f, 0.55f, {{TP_DECAY, 0.6f}});
			w.steps(0, "X...X...X...X...");
			w.euclid(1, 16, 3, 2, 100);
			w.euclid(2, 12, 5, 0, 90);
			w.euclid(3, 14, 7, 1, 80);
			w.euclid(4, 9, 4, 0, 85);
			w.euclid(5, 7, 3, 0, 70);
			w.steps(6, "oxoooxoooxoooxoo").late(6, 2);
			w.steps(7, "x...............................................................").cond(7, 0, ratioCond(1, 2));
			// Step 2: the toms in the room, the shaker high-passed, glue.
			w.fx(1, {{TF_VERB, 0.15f}});
			w.fx(2, {{TF_VERB, 0.15f}});
			w.fx(6, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.machine({{M_VERB_SIZE, 0.45f}, {M_GLUE, 0.25f}});
			break;
		case 8:  // TECHNO: 130 and up. A driven 909 kick, a clap in the room, 16ths
			// of closed hat, the open hat on the off-beats, a rim in the echo, the
			// rumble (a low tom through a 24 dB low pass into the reverb, ducking
			// under the kick), a ride, a stab in the echo.
			// (lot 0812) DECAY 0.45 -> 0.85: -20 dB in about 160 ms (was 75, 17 % under 100 Hz).
			w.sound(0, "KICK", I909_BD, 0.86f, 0.5f, {{TP_TUNE, 0.38f}, {TP_DECAY, 0.85f}, {TP_C1, 0.6f}, {TP_C2, 0.55f}});
			w.fx(0, {{TF_DRIVE, 0.3f}, {TF_PENV, 0.56f}, {TF_PTIME, 0.2f}});
			w.sound(1, "CLAP", I909_CP, 0.58f, 0.5f, {{TP_DECAY, 0.45f}});
			w.fx(1, {{TF_VERB, 0.25f}, {TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.4f}});
			w.sound(2, "HAT C", I808_CH, 0.48f, 0.56f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}, {TP_C1, 0.75f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.62f}});
			w.sound(3, "HAT O", I808_OH, 0.44f, 0.44f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.35f}, {TP_C1, 0.7f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(4, "RIM", I909_RS, 0.42f, 0.62f);
			w.fx(4, {{TF_ECHO, 0.3f}});
			w.sound(5, "RUMBLE", I909_LT, 0.6f, 0.5f, {{TP_TUNE, 0.1f}, {TP_DECAY, 0.8f}});
			w.fx(5, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.36f}, {TF_RESO, 0.3f}, {TF_VERB, 0.55f}, {TF_DUCK, 0.85f}, {TF_DRIVE, 0.4f}});
			w.sound(6, "RIDE", I606_CY, 0.3f, 0.6f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.45f}});
			w.fx(6, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(7, "STAB", ISYN_FM, 0.36f, 0.4f,
			        {{TP_TUNE, 0.55f}, {TP_DECAY, 0.3f}, {TP_C1, 0.55f}, {TP_C2, 0.6f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.3f}, {TP_X4, 0.3f}});
			w.fx(7, {{TF_ECHO, 0.45f}, {TF_VERB, 0.2f}, {TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.62f}, {TF_RESO, 0.35f},
			         {TF_LDEST, LD_CUTOFF}, {TF_LSYNC, 6.f}, {TF_LDEPTH, 0.7f}, {TF_LWAVE, LW_TRI}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.5f}, {M_ECHO_TONE, 0.42f}, {M_VERB_SIZE, 0.62f}, {M_VERB_TONE, 0.4f},
			           {M_GLUE, 0.35f}, {M_SC_RELEASE, 0.35f}});
			w.alt(0, {{TP_DECAY, 1.f}});  // (lot 0812) 0.7
			w.alt(3, {{TP_DECAY, 0.6f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").on(1, 15, 64).cond(1, 15, COND_FILL);
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 85);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "...x..x....x..x.").prob(4, 14, 60);
			w.steps(5, "..x.x.x...x.x.x.");
			w.steps(6, "x.x.x.x.x.x.x.x.");
			w.euclid(7, 16, 3, 2, 90);
			w.lock(7, 2, soundFx(TF_CUTOFF), 0.7f);
			break;

		case 9:  // HOUSE: 124, swung. A round 909 kick, an 808 clap in the room,
			// closed hats late on the off-sixteenths, the open hat, a shaker, a
			// conga, a rim, and a bass (an FM thump through the SEM low pass) ducking
			// under the kick.
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.5f}, {TP_C1, 0.45f}, {TP_C2, 0.45f}});
			w.sound(1, "CLAP", I808_CP, 0.56f, 0.48f, {{TP_C1, 0.55f}});
			w.fx(1, {{TF_VERB, 0.28f}});
			w.sound(2, "HAT C", I808_CH, 0.44f, 0.58f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.3f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(3, "HAT O", I808_OH, 0.42f, 0.42f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.4f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}, {TF_VERB, 0.1f}});
			w.sound(4, "SHAKER", I78_MA, 0.4f, 0.64f, {{TP_DECAY, 0.45f}});
			w.sound(5, "CONGA", I808_MC, 0.45f, 0.34f, {{TP_TUNE, 0.5f}});
			w.fx(5, {{TF_VERB, 0.12f}});
			w.sound(6, "RIM", I808_RS, 0.38f, 0.6f);
			w.fx(6, {{TF_ECHO, 0.22f}});
			w.sound(7, "BASS", ISYN_FM, 0.6f, 0.5f,
			        {{TP_TUNE, 0.22f}, {TP_DECAY, 0.45f}, {TP_C1, 0.25f}, {TP_C2, 0.25f}, {TP_X1, 0.15f}, {TP_X2, 0.2f}, {TP_X3, 0.2f}, {TP_X4, 0.3f}});
			w.fx(7, {{TF_FTYPE, FK_SEM}, {TF_CUTOFF, 0.5f}, {TF_RESO, 0.3f}, {TF_FENV, 0.7f}, {TF_FDEC, 0.3f}, {TF_DUCK, 0.6f}, {TF_DRIVE, 0.2f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.5f}, {M_GLUE, 0.3f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...");
			w.steps(2, "x...x...x...x...").on(2, 7, 40).on(2, 15, 40).late(2, 3);
			w.steps(3, "..x...x...x...x.").prob(3, 6, 50);
			w.steps(4, "oxoxoxoxoxoxoxox").late(4, 3);
			w.steps(5, "......x....x..o.").late(5, 2);
			w.steps(6, ".x.......x....x.");
			w.steps(7, "..x...x..xx...x.").lock(7, 9, TP_TUNE, 0.27f).lock(7, 10, TP_TUNE, 0.3f);
			break;

		case 10:  // DNB: 172. Two-step: a tight 909 kick, a cracking snare in the room,
			// ghost snares, 606 hats, a ride, a reese-like sub (FM, low pass,
			// LFO on the cutoff) ducking under the kick.
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.3f}, {TP_C1, 0.7f}, {TP_C2, 0.6f}});
			w.fx(0, {{TF_DRIVE, 0.2f}});
			w.sound(1, "SNARE", I909_SD, 0.66f, 0.5f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.45f}, {TP_C1, 0.6f}, {TP_C2, 0.7f}});
			w.fx(1, {{TF_VERB, 0.22f}, {TF_DRIVE, 0.25f}});
			w.sound(2, "GHOST", I909_SD, 0.42f, 0.56f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}, {TP_C2, 0.5f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.45f}});
			w.sound(3, "HAT", I606_CH, 0.44f, 0.62f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(4, "RIDE", I606_CY, 0.28f, 0.4f, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.4f}});
			w.sound(5, "SHAKER", I808_MA, 0.36f, 0.36f);
			w.sound(6, "PERC", I78_RS, 0.34f, 0.7f);
			w.fx(6, {{TF_ECHO, 0.3f}});
			w.sound(7, "SUB", ISYN_FM, 0.62f, 0.5f,
			        {{TP_TUNE, 0.2f}, {TP_DECAY, 0.7f}, {TP_C1, 0.3f}, {TP_C2, 0.5f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.45f}, {TP_X4, 0.8f}});
			w.fx(7, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.45f}, {TF_RESO, 0.25f}, {TF_DUCK, 0.7f}, {TF_DRIVE, 0.35f},
			         {TF_LDEST, LD_CUTOFF}, {TF_LSYNC, 4.f}, {TF_LDEPTH, 0.62f}, {TF_LWAVE, LW_TRI}});
			w.machine({{M_ECHO_TIME, 2.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.3f}, {M_SC_RELEASE, 0.25f}});
			w.steps(0, "X.........x.....");
			w.steps(1, "....X.......X...");
			w.steps(2, ".......-.-....-.").probBelow(2, 40, 70);
			w.steps(3, "x.x.x.x.x.x.x.x.").on(3, 7, 40).on(3, 15, 40);
			w.steps(4, "x...x...x...x...");
			w.steps(5, "oooooooooooooooo").probBelow(5, 64, 60);
			w.steps(6, "......x.......x.").cond(6, 14, ratioCond(2, 2));
			w.steps(7, "x.........x..x..");
			break;

		case 11:  // DUBTECH: dub techno, 120. A round 808 kick, a rim in a long dark
			// echo, a chord-like stab (FM, band pass) into the echo and the room,
			// hats with a little echo, a cymbal swept by a slow LFO, the returns
			// ducking under the kick, tape.
			w.sound(0, "KICK", I808_BD, 0.85f, 0.5f, {{TP_TUNE, 0.4f}, {TP_DECAY, 0.55f}, {TP_C1, 0.4f}, {TP_C2, 0.35f}});
			w.sound(1, "RIM", I808_RS, 0.4f, 0.58f);
			w.fx(1, {{TF_ECHO, 0.55f}, {TF_VERB, 0.2f}});
			w.sound(2, "STAB", ISYN_FM, 0.42f, 0.45f,
			        {{TP_TUNE, 0.48f}, {TP_DECAY, 0.4f}, {TP_C1, 0.45f}, {TP_C2, 0.7f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.35f}, {TP_X4, 0.5f}});
			w.fx(2, {{TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.6f}, {TF_RESO, 0.2f}, {TF_ECHO, 0.6f}, {TF_VERB, 0.45f},
			         {TF_LDEST, LD_CUTOFF}, {TF_LSYNC, 7.f}, {TF_LDEPTH, 0.65f}});
			w.sound(3, "HAT", I808_CH, 0.42f, 0.62f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.3f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}, {TF_ECHO, 0.15f}});
			w.sound(4, "HAT O", I808_OH, 0.36f, 0.4f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.4f}});
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(5, "NOISE", I606_CY, 0.26f, 0.5f, {{TP_DECAY, 0.8f}});
			w.fx(5, {{TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.55f}, {TF_RESO, 0.4f}, {TF_VERB, 0.4f},
			         {TF_LDEST, LD_CUTOFF}, {TF_LSYNC, 7.f}, {TF_LDEPTH, 0.8f}, {TF_LWAVE, LW_SMOOTH}});
			w.sound(6, "SNAP", I909_RS, 0.32f, 0.68f);
			w.fx(6, {{TF_ECHO, 0.35f}});
			w.sound(7, "SUB", ISYN_DRUM, 0.5f, 0.5f,
			        {{TP_TUNE, 0.15f}, {TP_DECAY, 0.55f}, {TP_C1, 0.2f}, {TP_C2, 0.f}, {TP_X1, 0.5f}, {TP_X2, 0.1f},
			         {TP_X3, 0.6f}, {TP_X4, 0.2f}, {TP_X5, 0.3f}, {TP_X6, 0.f}});
			w.fx(7, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.42f}, {TF_DUCK, 0.6f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.68f}, {M_ECHO_TONE, 0.3f}, {M_ECHO_LEVEL, 0.75f}, {M_VERB_SIZE, 0.75f},
			           {M_VERB_TONE, 0.38f}, {M_FX_DUCK, 0.45f}, {M_TAPE, 0.35f}, {M_GLUE, 0.2f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "...x.......x..x.").prob(1, 14, 50);
			w.steps(2, "..x.......x.....").cond(2, 10, ratioCond(1, 2));
			w.steps(3, "x...xo..x...xo..").late(3, 2);
			w.steps(4, "..x...x...x...x.");
			w.steps(5, "x...............................");
			w.steps(6, ".......x.......x").prob(6, 7, 60);
			w.steps(7, "..x...x...x...x.");
			break;

		case 12:  // ELECTRO: electro and hip-hop. A long 808 boom, an 808 snare with
			// crushed grit, the clap, swung hats, the cowbell, toms, a zap (FM with
			// a falling pitch envelope).
			w.sound(0, "BOOM", I808_BD, 0.74f, 0.5f, {{TP_TUNE, 0.36f}, {TP_DECAY, 0.68f}, {TP_C1, 0.35f}, {TP_C2, 0.3f}});
			w.fx(0, {{TF_DRIVE, 0.15f}});
			w.sound(1, "SNARE", I808_SD, 0.6f, 0.5f, {{TP_TUNE, 0.45f}, {TP_C1, 0.4f}, {TP_C2, 0.7f}});
			w.fx(1, {{TF_CRUSH, 0.3f}, {TF_BITS, 0.3f}, {TF_VERB, 0.15f}});
			w.sound(2, "CLAP", I808_CP, 0.5f, 0.46f);
			w.fx(2, {{TF_VERB, 0.2f}});
			w.sound(3, "HAT", I808_CH, 0.42f, 0.6f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.3f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(4, "COWBELL", I808_CB, 0.32f, 0.64f);
			w.fx(4, {{TF_ECHO, 0.2f}});
			w.sound(5, "TOM HI", I808_HT, 0.45f, 0.66f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.5f}});
			w.sound(6, "TOM LO", I808_LT, 0.5f, 0.34f, {{TP_TUNE, 0.4f}, {TP_DECAY, 0.55f}});
			w.sound(7, "ZAP", ISYN_FM, 0.38f, 0.5f,
			        {{TP_TUNE, 0.65f}, {TP_DECAY, 0.3f}, {TP_C1, 0.5f}, {TP_C2, 0.5f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.2f}, {TP_X4, 0.3f}});
			w.fx(7, {{TF_PENV, 0.15f}, {TF_PTIME, 0.35f}, {TF_ECHO, 0.25f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.3f}, {M_TAPE, 0.2f}});
			w.steps(0, "X..x..X...x.x...");
			w.steps(1, "....x.......x...");
			w.steps(2, "....x.......x..o").cond(2, 15, COND_FILL);
			w.steps(3, "x.xox.xox.xox.xo").late(3, 3);
			w.steps(4, "......x.......x.").cond(4, 14, ratioCond(1, 2));
			w.steps(5, "...........x....").cond(5, 11, ratioCond(2, 2));
			w.steps(6, ".............x.x").cond(6, 13, ratioCond(2, 2)).cond(6, 15, ratioCond(2, 2));
			w.steps(7, "................................x...............................").cond(7, 32, ratioCond(1, 2));
			break;

		case 13:  // AMBIENT: downtempo. A soft CR-78 kick, a rim in a long echo, an
			// open hat that swells (amp attack) through a low pass, a shaker in
			// the room, an FM bell in the big room, a pad (drum synth held open,
			// slow LFO on the cutoff) ducking under the kick, tape.
			w.sound(0, "KICK", I78_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.65f}});
			w.sound(1, "RIM", I808_RS, 0.38f, 0.6f);
			w.fx(1, {{TF_ECHO, 0.5f}, {TF_VERB, 0.35f}});
			w.sound(2, "SWELL", I606_OH, 0.62f, 0.4f, {{TP_DECAY, 0.95f}});
			w.fx(2, {{TF_ATK, 0.32f}, {TF_HOLD, 0.25f}, {TF_DEC, 0.45f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.75f}, {TF_VERB, 0.5f}});
			w.sound(3, "SHAKER", I78_MA, 0.36f, 0.66f, {{TP_DECAY, 0.55f}});
			w.fx(3, {{TF_VERB, 0.35f}});
			w.sound(4, "BELL", ISYN_FM, 0.34f, 0.36f,
			        {{TP_TUNE, 0.78f}, {TP_DECAY, 0.75f}, {TP_C1, 0.3f}, {TP_C2, 0.85f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.1f}, {TP_X4, 0.6f}});
			w.fx(4, {{TF_VERB, 0.6f}, {TF_ECHO, 0.3f}});
			w.sound(5, "CLAVE", I78_CL, 0.3f, 0.7f, {{TP_TUNE, 0.45f}});
			w.fx(5, {{TF_VERB, 0.3f}});
			w.sound(6, "PAD", ISYN_DRUM, 0.42f, 0.5f,
			        {{TP_TUNE, 0.38f}, {TP_DECAY, 0.95f}, {TP_C1, 0.f}, {TP_C2, 0.5f}, {TP_X1, 0.3f}, {TP_X2, 0.2f},
			         {TP_X3, 0.3f}, {TP_X4, 0.3f}, {TP_X5, 0.7f}, {TP_X6, 0.f}});
			w.fx(6, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.5f}, {TF_RESO, 0.3f}, {TF_ATK, 0.4f}, {TF_VERB, 0.6f}, {TF_DUCK, 0.5f},
			         {TF_LDEST, LD_CUTOFF}, {TF_LSYNC, 7.f}, {TF_LDEPTH, 0.75f}, {TF_LWAVE, LW_SMOOTH}});
			w.sound(7, "TOM", I78_LC, 0.4f, 0.3f);
			w.fx(7, {{TF_VERB, 0.3f}});
			w.machine({{M_ECHO_TIME, 6.f}, {M_ECHO_FBK, 0.6f}, {M_ECHO_TONE, 0.35f}, {M_VERB_SIZE, 0.85f}, {M_VERB_TONE, 0.42f},
			           {M_GLUE, 0.15f}, {M_TAPE, 0.25f}, {M_SC_RELEASE, 0.6f}});
			w.steps(0, "X.........x.....X.......o.......");
			w.steps(1, "......x...............x.........").prob(1, 22, 60);
			w.steps(2, "x...............................");
			w.steps(3, "..o...x...o...x...o...x...o...x.").late(3, 3);
			w.steps(4, "........x.......................x.......................").cond(4, 32, ratioCond(1, 2));
			w.euclid(5, 16, 3, 1, 70);
			w.steps(6, "x...............................................................");
			w.steps(7, "....................x.....x.....").prob(7, 26, 50);
			break;

		case 14:  // MINIMAL: minimal techno and microhouse, 126. A short 909 kick,
			// clicks (drum synth through a high pass), a rim in a sixteenth echo,
			// claves, a perc whose pitch an LFO turns over two bars, a crushed
			// shaker, a clap.
			// (lot 0812) DECAY 0.3 -> 0.65 (it fell -20 dB in 50 ms, 10 % under 100 Hz).
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.65f}, {TP_C1, 0.55f}, {TP_C2, 0.5f}});
			w.fx(0, {{TF_HOLD, 0.15f}, {TF_DEC, 0.35f}});
			w.sound(1, "CLICK", ISYN_DRUM, 0.4f, 0.6f,
			        {{TP_TUNE, 0.85f}, {TP_DECAY, 0.08f}, {TP_C1, 0.f}, {TP_C2, 0.6f}, {TP_X1, 0.1f}, {TP_X2, 0.7f},
			         {TP_X3, 0.8f}, {TP_X4, 0.9f}, {TP_X5, 0.1f}, {TP_X6, 0.8f}});
			w.fx(1, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.65f}});
			w.sound(2, "RIM", I808_RS, 0.38f, 0.4f);
			w.fx(2, {{TF_ECHO, 0.35f}});
			w.sound(3, "CLAVE", I78_CL, 0.34f, 0.66f, {{TP_TUNE, 0.5f}});
			w.sound(4, "PERC", ISYN_FM, 0.4f, 0.36f,
			        {{TP_TUNE, 0.6f}, {TP_DECAY, 0.22f}, {TP_C1, 0.5f}, {TP_C2, 0.4f}, {TP_X1, 0.2f}, {TP_X2, 0.1f}, {TP_X3, 0.1f}, {TP_X4, 0.2f}});
			w.fx(4, {{TF_LDEST, LD_TUNE}, {TF_LSYNC, 6.f}, {TF_LDEPTH, 0.56f}, {TF_LWAVE, LW_SH}, {TF_ECHO, 0.2f}});
			w.sound(5, "SHAKER", I808_MA, 0.36f, 0.62f);
			w.fx(5, {{TF_CRUSH, 0.25f}, {TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(6, "CLAP", I909_CP, 0.44f, 0.5f, {{TP_DECAY, 0.35f}});
			w.fx(6, {{TF_VERB, 0.25f}});
			w.sound(7, "HAT", I606_OH, 0.34f, 0.56f, {{TP_DECAY, 0.3f}});
			w.fx(7, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.machine({{M_ECHO_TIME, 2.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.55f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.3f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, ".x...x.x.x...x..").probBelow(1, 100, 75);
			w.steps(2, "...x......x..x..").late(2, 2);
			w.euclid(3, 16, 5, 3, 80);
			w.steps(4, "..x..x....x..x..x.....").late(4, 2);
			w.steps(5, "xoxoxoxoxoxoxoxo").late(5, 3);
			w.steps(6, "............x...").cond(6, 12, ratioCond(2, 2));
			w.steps(7, "..x...x...x...x.");
			break;

		case 15:  // INIT: eight plain 808 voices, nothing written, nothing added.
			w.sound(0, "KICK", I808_BD, 0.85f, 0.5f);
			w.sound(1, "SNARE", I808_SD, 0.6f, 0.5f);
			w.sound(2, "HAT C", I808_CH, 0.5f, 0.5f);
			w.sound(3, "HAT O", I808_OH, 0.5f, 0.5f);
			w.sound(4, "TOM", I808_LT, 0.6f, 0.5f);
			w.sound(5, "CLAP", I808_CP, 0.6f, 0.5f);
			w.sound(6, "RIM", I808_RS, 0.5f, 0.5f);
			w.sound(7, "COWBELL", I808_CB, 0.4f, 0.5f);
			break;

		// --- the ACOUSTIC family (Acoustic.hpp) ---------------------------------------------
		// A degree of Core's scale for the melodic voices: TUNE = 0.5 + degree / 20.
		case 16: {  // ORIENT: the maqsum of the darbuka (DOUM TEK . TEK DOUM . TEK .),
			// the KA filling between, the riqq's sixteenths, the bendir under
			// the doum, an udu now and then, a shaker, and a tek in the echo
			// (a ghost, then a roll on FILL).
			const int DOUM = acousticInstrument(acoustic::DRB_DOUM), TEK = acousticInstrument(acoustic::DRB_TEK);
			w.sound(0, "DOUM", DOUM, 0.86f, 0.5f);
			w.fx(0, {{TF_VERB, 0.12f}});
			w.sound(1, "TEK", TEK, 0.66f, 0.56f);
			w.fx(1, {{TF_VERB, 0.15f}});
			w.sound(2, "KA", acousticInstrument(acoustic::DRB_KA), 0.5f, 0.44f);
			w.sound(3, "RIQQ", acousticInstrument(acoustic::RIQQ), 0.48f, 0.66f, {{TP_TUNE, 0.55f}});
			w.fx(3, {{TF_VERB, 0.18f}});
			w.sound(4, "BENDIR", acousticInstrument(acoustic::BENDIR), 0.62f, 0.36f, {{TP_TUNE, 0.45f}});
			w.fx(4, {{TF_VERB, 0.2f}});
			w.sound(5, "UDU", acousticInstrument(acoustic::UDU), 0.62f, 0.3f, {{TP_TUNE, 0.42f}});
			w.fx(5, {{TF_ECHO, 0.15f}, {TF_VERB, 0.2f}});
			w.sound(6, "SHAKER", acousticInstrument(acoustic::SHAKER), 0.4f, 0.72f, {{TP_DECAY, 0.35f}});
			w.sound(7, "TEK FX", TEK, 0.42f, 0.62f, {{TP_TUNE, 0.6f}});
			w.fx(7, {{TF_ECHO, 0.45f}, {TF_VERB, 0.25f}});
			w.alt(0, {{TP_C2, 0.6f}});   // a doum nearer the rim
			w.alt(1, {{TP_C1, 0.5f}});   // a muted tek
			w.alt(2, {{TP_TUNE, 0.6f}});
			w.alt(3, {{TP_C2, 0.95f}});  // all jingles
			w.alt(4, {{TP_X1, 0.9f}});   // the snare buzzes
			w.alt(5, {{TP_C2, 1.f}});    // a deeper bloop
			w.alt(6, {{TP_DECAY, 0.7f}});
			w.alt(7, {{TP_TUNE, 0.7f}});
			w.steps(0, "X.......x.......");
			w.steps(1, "..x...x.....x...");
			w.steps(2, ".-.o.-...-.o.-.o").probBelow(2, 64, 70);
			w.steps(3, "x-o-x-o-x-o-x-oo").late(3, 2);
			w.steps(4, "x.........x.....");
			w.steps(5, "........................x...x...").cond(5, 28, ratioCond(1, 2));
			w.steps(6, "oxoxoxoxoxoxoxox").late(6, 3).probBelow(6, 64, 85);
			w.steps(7, "..........o....x").cond(7, 15, COND_FILL).ratchet(7, 15, 4);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.4f}, {M_ECHO_TONE, 0.55f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.15f}});
		} break;

		case 17: {  // HANDPAN: psychill in Core's scale. The ding (the root, low),
			// two note fields playing a melody of locked degrees, the slap of a
			// damped field as a ghost, a kalimba answering, a shaker, a bowl
			// every four bars, an udu for the low end.
			const int HANG = acousticInstrument(acoustic::HANG);
			auto deg = [](int d) { return 0.5f + d / 20.f; };
			w.sound(0, "DING", HANG, 0.8f, 0.5f, {{TP_TUNE, deg(-7)}, {TP_DECAY, 0.6f}});
			w.fx(0, {{TF_VERB, 0.25f}});
			w.sound(1, "FIELD A", HANG, 0.62f, 0.38f, {{TP_TUNE, deg(0)}});
			w.fx(1, {{TF_VERB, 0.3f}, {TF_ECHO, 0.12f}});
			w.sound(2, "FIELD B", HANG, 0.58f, 0.62f, {{TP_TUNE, deg(2)}, {TP_C2, 0.65f}});
			w.fx(2, {{TF_VERB, 0.3f}, {TF_ECHO, 0.2f}});
			w.sound(3, "TAK", HANG, 0.5f, 0.55f, {{TP_TUNE, deg(4)}, {TP_C1, 0.85f}, {TP_C2, 0.9f}});
			w.sound(4, "KALIMBA", acousticInstrument(acoustic::KALIMBA), 0.5f, 0.7f, {{TP_TUNE, deg(0)}, {TP_C2, 0.3f}});
			w.fx(4, {{TF_ECHO, 0.3f}, {TF_VERB, 0.25f}});
			w.sound(5, "SHAKER", acousticInstrument(acoustic::SHAKER), 0.36f, 0.3f, {{TP_DECAY, 0.4f}, {TP_C2, 0.4f}});
			w.sound(6, "BOWL", acousticInstrument(acoustic::BOWL), 0.5f, 0.5f, {{TP_TUNE, deg(-3)}, {TP_DECAY, 0.45f}});
			w.fx(6, {{TF_VERB, 0.45f}});
			w.sound(7, "UDU", acousticInstrument(acoustic::UDU), 0.66f, 0.45f, {{TP_TUNE, 0.4f}});
			w.alt(0, {{TP_C1, 0.6f}});
			w.alt(1, {{TP_TUNE, deg(5)}});
			w.alt(2, {{TP_TUNE, deg(7)}});
			w.alt(3, {{TP_TUNE, deg(1)}});
			w.alt(4, {{TP_TUNE, deg(7)}});
			w.alt(5, {{TP_DECAY, 0.75f}});
			w.alt(6, {{TP_TUNE, deg(1)}});
			w.alt(7, {{TP_C2, 1.f}});
			w.steps(0, "X.........x.....X.......o.......");
			w.steps(1, "..x.....o.x.......x...o...x.....");
			{
				const int at[6] = {2, 8, 10, 18, 22, 26}, d[6] = {0, 2, 4, 3, 1, 2};
				for (int i = 0; i < 6; i++)
					w.lock(1, at[i], TP_TUNE, deg(d[i]));
			}
			w.steps(2, "....x.......x.o.....x.......x...");
			{
				const int at[5] = {4, 12, 14, 20, 28}, d[5] = {4, 5, 4, 6, 7};
				for (int i = 0; i < 5; i++)
					w.lock(2, at[i], TP_TUNE, deg(d[i]));
			}
			w.steps(3, ".-.-...-.-.-...-");
			w.steps(4, "................................................x.x.....x.......").cond(4, 48, ratioCond(1, 2));
			w.lock(4, 50, TP_TUNE, deg(2)).lock(4, 56, TP_TUNE, deg(4));
			w.steps(5, "oxoxoxoxoxoxoxox").late(5, 3).probBelow(5, 64, 80);
			w.steps(6, "x...............................................................");
			w.steps(7, "......x.........").cond(7, 6, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.45f}, {M_VERB_SIZE, 0.7f}, {M_VERB_TONE, 0.45f}, {M_TAPE, 0.15f}});
		} break;

		case 18: {  // RITUEL: a ceremony in the forest. The udu as the pulse, two
			// singing bowls a fifth apart over four bars, two shakers (one quick,
			// one long), the bendir, a wood block and claves on Euclids.
			const int BOWL = acousticInstrument(acoustic::BOWL), SHAKE = acousticInstrument(acoustic::SHAKER);
			w.sound(0, "UDU", acousticInstrument(acoustic::UDU), 0.85f, 0.5f, {{TP_TUNE, 0.38f}, {TP_C2, 0.75f}});
			w.fx(0, {{TF_VERB, 0.2f}});
			w.sound(1, "BOWL", BOWL, 0.55f, 0.4f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.65f}, {TP_C2, 0.4f}});
			w.fx(1, {{TF_VERB, 0.5f}});
			w.sound(2, "BOWL 5", BOWL, 0.45f, 0.62f, {{TP_TUNE, 0.7f}, {TP_DECAY, 0.6f}, {TP_C2, 0.7f}});
			w.fx(2, {{TF_VERB, 0.5f}, {TF_ECHO, 0.15f}});
			w.sound(3, "SHAKER", SHAKE, 0.42f, 0.66f, {{TP_DECAY, 0.3f}, {TP_C2, 0.6f}});
			w.sound(4, "RAIN", SHAKE, 0.36f, 0.34f, {{TP_TUNE, 0.35f}, {TP_DECAY, 0.85f}, {TP_C2, 0.25f}});
			w.fx(4, {{TF_VERB, 0.35f}});
			w.sound(5, "BENDIR", acousticInstrument(acoustic::BENDIR), 0.6f, 0.45f, {{TP_TUNE, 0.4f}, {TP_X1, 0.7f}});
			w.fx(5, {{TF_VERB, 0.25f}});
			w.sound(6, "WOOD", acousticInstrument(acoustic::WOODBLOCK), 0.42f, 0.28f, {{TP_TUNE, 0.45f}});
			w.fx(6, {{TF_ECHO, 0.25f}});
			w.sound(7, "CLAVES", acousticInstrument(acoustic::CLAVES), 0.36f, 0.74f, {{TP_TUNE, 0.45f}});
			w.fx(7, {{TF_VERB, 0.2f}});
			w.alt(0, {{TP_C1, 0.6f}});
			w.alt(1, {{TP_TUNE, 0.6f}});
			w.alt(2, {{TP_TUNE, 0.8f}});
			w.alt(3, {{TP_DECAY, 0.6f}});
			w.alt(4, {{TP_TUNE, 0.6f}});
			w.alt(5, {{TP_C2, 0.2f}});
			w.alt(6, {{TP_TUNE, 0.6f}});
			w.alt(7, {{TP_TUNE, 0.55f}});
			w.steps(0, "X.....x...X.....X.....x...x.....");
			w.steps(1, "x...............................................................");
			w.steps(2, "................................x...............................");
			w.steps(3, "..x...x...x...x.").late(3, 3).probBelow(3, 100, 85);
			w.steps(4, "x...............................");
			w.steps(5, "....x.......x..o").cond(5, 15, ratioCond(2, 2));
			w.euclid(6, 12, 5, 0, 80);
			w.euclid(7, 16, 3, 2, 70);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.5f}, {M_ECHO_TONE, 0.4f}, {M_VERB_SIZE, 0.8f}, {M_VERB_TONE, 0.45f}, {M_TAPE, 0.2f}});
		} break;

		case 19: {  // MIXTE: electro-acoustic forest psy at 145. FOREST's rolling
			// drum-synth kick and a 909 clap, an 808 open hat on the off-beats,
			// and the hands: shaker sixteenths, djembe tones and slaps, the
			// bayan's rising GE and the dayan's NA, ducking under the kick.
			const int DJ = acousticInstrument(acoustic::DJEMBE);
			// (lot 0812) The kick: FOREST K (the 808 soft and round) under the
			// hands; was FOREST's drum synth (TUNE 0.27, DECAY 0.47, BEND 0.55,
			// NOISE 0, B.TIME 0.36, DRIVE 0.35, TONE 0.72, N.COLOR 0.5, N.DECAY
			// 0.25, SNAP 0.45), the same kick as FOREST's.
			w.sound(0, "KICK", variantNamed("FOREST K"), 0.86f, 0.5f);
			w.sound(1, "CLAP", I909_CP, 0.56f, 0.46f, {{TP_DECAY, 0.42f}});
			w.fx(1, {{TF_VERB, 0.22f}});
			w.sound(2, "HAT O", I808_OH, 0.46f, 0.42f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.38f}, {TP_C1, 0.66f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(3, "SHAKER", acousticInstrument(acoustic::SHAKER), 0.44f, 0.62f, {{TP_DECAY, 0.25f}, {TP_C2, 0.65f}});
			w.fx(3, {{TF_DUCK, 0.3f}});
			w.sound(4, "DJ TONE", DJ, 0.58f, 0.34f, {{TP_TUNE, 0.55f}, {TP_C2, 0.5f}});
			w.fx(4, {{TF_DUCK, 0.4f}, {TF_VERB, 0.12f}});
			w.sound(5, "DJ SLAP", DJ, 0.5f, 0.7f, {{TP_TUNE, 0.55f}, {TP_C2, 0.95f}});
			w.fx(5, {{TF_ECHO, 0.2f}, {TF_DUCK, 0.3f}});
			w.sound(6, "GE", acousticInstrument(acoustic::TABLA_GE), 0.6f, 0.4f, {{TP_C2, 0.5f}});
			w.fx(6, {{TF_DUCK, 0.6f}});
			w.sound(7, "NA", acousticInstrument(acoustic::TABLA_NA), 0.48f, 0.6f);
			w.fx(7, {{TF_ECHO, 0.15f}, {TF_DUCK, 0.3f}});
			w.alt(0, {{TP_DECAY, 0.62f}});  // (lot 0812) the 808's TONE stays (was C1 0.75 with the drum synth)
			w.alt(1, {{TP_TUNE, 0.62f}});
			w.alt(2, {{TP_DECAY, 0.7f}});
			w.alt(3, {{TP_DECAY, 0.6f}});
			w.alt(4, {{TP_C2, 0.1f}});  // the bass of the djembe
			w.alt(5, {{TP_TUNE, 0.7f}});
			w.alt(6, {{TP_C1, 0.6f}});  // a bayan pressed high
			w.alt(7, {{TP_C2, 0.9f}});  // TIN
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").on(1, 15, 64).cond(1, 15, COND_FILL).ratchet(1, 15, 3);
			w.steps(2, "..x...x...x...x.");
			w.steps(3, "xoxoxoxoxoxoxoxo").late(3, 3).probBelow(3, 64, 85);
			w.steps(4, ".x.....x.x...x..").late(4, 2);
			w.steps(5, "...........x...x").cond(5, 15, ratioCond(2, 2));
			w.steps(6, "......x.........").on(6, 14, 64).cond(6, 14, ratioCond(1, 2));
			w.steps(7, "...o..o....o.o..").late(7, 2).probBelow(7, 64, 75);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.4f}, {M_ECHO_TONE, 0.45f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.25f}, {M_SC_RELEASE, 0.35f}});
		} break;
		// --- 2026-11-02: twelve more styles (the indices go on from 20: the
		// numbers saved in patches keep their kit). Browse shows them sorted
		// by style (kKitOrder below), not in this order.
		case 20:  // TRANCE: 138. A driven 909 kick, the clap, the open hat on every
			// off-beat, 16ths of closed hat, a ride, a rim in the echo, a rolling
			// FM bass on the three sixteenths after the kick ducking under it, a
			// crash every eight bars.
			// (lot 0812) The kick: PSY KICK (-20 dB in about 285 ms), a TRANSIENT on
			// it; was the 909's (TUNE 0.4, DECAY 0.4, P.TIME 0.6, ATTACK 0.6: 65 ms).
			w.sound(0, "KICK", variantNamed("PSY KICK"), 0.86f, 0.5f);
			w.fx(0, {{TF_DRIVE, 0.25f}});
			w.insert(0, core::IFX_TRANSIENT, 1.f, {{sons4::TS_ATTACK, 0.72f}, {sons4::TS_SUSTAIN, 0.5f}});
			w.sound(1, "CLAP", I909_CP, 0.56f, 0.5f, {{TP_DECAY, 0.5f}});
			w.fx(1, {{TF_VERB, 0.3f}});
			w.sound(2, "HAT C", I808_CH, 0.42f, 0.58f, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.22f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.62f}});
			w.sound(3, "HAT O", I808_OH, 0.48f, 0.42f, {{TP_TUNE, 0.62f}, {TP_DECAY, 0.35f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(4, "RIDE", I606_CY, 0.28f, 0.62f, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.4f}});
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(5, "RIM", I909_RS, 0.36f, 0.66f);
			w.fx(5, {{TF_ECHO, 0.35f}});
			w.sound(6, "BASS", ISYN_FM, 0.62f, 0.5f,
			        {{TP_TUNE, 0.24f}, {TP_DECAY, 0.3f}, {TP_C1, 0.3f}, {TP_C2, 0.45f}, {TP_X1, 0.1f}, {TP_X2, 0.2f}, {TP_X3, 0.25f}, {TP_X4, 0.3f}});
			w.fx(6, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.5f}, {TF_RESO, 0.25f}, {TF_FENV, 0.6f}, {TF_FDEC, 0.2f}, {TF_DUCK, 0.85f}, {TF_DRIVE, 0.25f}});
			w.sound(7, "CRASH", I78_CY, 0.34f, 0.5f, {{TP_DECAY, 0.8f}});
			w.fx(7, {{TF_VERB, 0.35f}, {TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.45f}, {M_VERB_SIZE, 0.65f}, {M_GLUE, 0.35f}, {M_SC_RELEASE, 0.3f}});
			w.alt(0, {{TP_DECAY, 0.6f}});
			w.alt(3, {{TP_DECAY, 0.55f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").on(1, 15, 64).cond(1, 15, COND_FILL);
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 85);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "x.x.x.x.x.x.x.x.").probBelow(4, 100, 90);
			w.steps(5, ".......x.......x").prob(5, 15, 50);
			w.steps(6, ".xxx.xxx.xxx.xxx");
			w.steps(7, "x...............................................................................................................................")
			    .cond(7, 0, ratioCond(1, 2));
			w.p.track[7].length = 64;  // (relecture) every 8 bars, as NIGHT's (the line is 128 long since kSteps is)
			break;

		case 21:  // HARDTECH: hard techno, 150. A 909 kick crushed and driven, the
			// rumble under it, a clap in a short room, 16ths of hat, the open hat,
			// a ride, an industrial metal and a stab in the echo.
			// (lot 0812) DECAY 0.5 -> 0.85 (it fell -20 dB in 100 ms, 24 % under 100 Hz).
			w.sound(0, "KICK", I909_BD, 0.86f, 0.5f, {{TP_TUNE, 0.35f}, {TP_DECAY, 0.85f}, {TP_C1, 0.75f}, {TP_C2, 0.7f}});
			w.fx(0, {{TF_DRIVE, 0.65f}, {TF_PENV, 0.6f}, {TF_PTIME, 0.2f}});
			w.sound(1, "RUMBLE", I909_LT, 0.62f, 0.5f, {{TP_TUNE, 0.08f}, {TP_DECAY, 0.85f}});
			w.fx(1, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.34f}, {TF_RESO, 0.35f}, {TF_VERB, 0.6f}, {TF_DUCK, 0.9f}, {TF_DRIVE, 0.6f}});
			w.sound(2, "CLAP", I909_CP, 0.56f, 0.5f, {{TP_DECAY, 0.4f}});
			w.fx(2, {{TF_VERB, 0.2f}, {TF_DRIVE, 0.3f}});
			w.sound(3, "HAT C", I808_CH, 0.46f, 0.58f, {{TP_TUNE, 0.7f}, {TP_DECAY, 0.2f}, {TP_C1, 0.8f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.65f}, {TF_DRIVE, 0.2f}});
			w.sound(4, "HAT O", I808_OH, 0.44f, 0.42f, {{TP_TUNE, 0.68f}, {TP_DECAY, 0.3f}});
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.62f}});
			w.sound(5, "RIDE", I606_CY, 0.3f, 0.64f, {{TP_TUNE, 0.7f}, {TP_DECAY, 0.35f}});
			w.sound(6, "METAL", I78_MB, 0.34f, 0.36f, {{TP_TUNE, 0.55f}});
			w.fx(6, {{TF_ECHO, 0.3f}, {TF_DRIVE, 0.4f}});
			w.sound(7, "STAB", ISYN_FM, 0.36f, 0.5f,
			        {{TP_TUNE, 0.5f}, {TP_DECAY, 0.25f}, {TP_C1, 0.7f}, {TP_C2, 0.75f}, {TP_X1, 0.f}, {TP_X2, 0.3f}, {TP_X3, 0.3f}, {TP_X4, 0.4f}});
			w.fx(7, {{TF_ECHO, 0.45f}, {TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.6f}, {TF_RESO, 0.4f}, {TF_DRIVE, 0.4f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.45f}, {M_VERB_SIZE, 0.45f}, {M_GLUE, 0.5f}, {M_TAPE, 0.25f}, {M_SC_RELEASE, 0.3f}});
			w.alt(0, {{TP_DECAY, 1.f}});  // (lot 0812) 0.75
			w.steps(0, "X...X...X...X...");
			w.steps(1, "..x.x.x...x.x.x.");
			w.steps(2, "....x.......x...").on(2, 14, 64).cond(2, 14, COND_FILL);
			w.steps(3, "xx.xxx.xxx.xxx.x").probBelow(3, 100, 90);
			w.steps(4, "..x...x...x...x.");
			w.steps(5, "x.x.x.x.x.x.x.x.");
			w.euclid(6, 16, 5, 3, 90);
			w.steps(7, "...x......x.....").cond(7, 10, ratioCond(1, 2));
			break;

		case 22:  // ACID: 130. An 808 kick and clap, 808 hats, a cowbell, and an
			// acid line: the drum synth through the MS-20 filter, resonant, its
			// envelope opening it, the notes and the accents written in locks.
			// (lot 0812) DECAY 0.42 -> 0.8 (it fell -20 dB in 60 ms, 14 % under 100 Hz).
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.8f}, {TP_C1, 0.55f}, {TP_C2, 0.5f}});
			w.sound(1, "CLAP", I808_CP, 0.54f, 0.48f);
			w.fx(1, {{TF_VERB, 0.25f}});
			w.sound(2, "HAT C", I808_CH, 0.44f, 0.6f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(3, "HAT O", I808_OH, 0.42f, 0.4f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.35f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(4, "COWBELL", I808_CB, 0.3f, 0.66f);
			w.fx(4, {{TF_ECHO, 0.25f}});
			w.sound(5, "RIM", I808_RS, 0.36f, 0.34f);
			w.sound(6, "ACID", ISYN_DRUM, 0.56f, 0.5f,
			        {{TP_TUNE, 0.3f}, {TP_DECAY, 0.35f}, {TP_C1, 0.2f}, {TP_C2, 0.f}, {TP_X1, 0.6f}, {TP_X2, 0.1f},
			         {TP_X3, 0.5f}, {TP_X4, 0.2f}, {TP_X5, 0.3f}, {TP_X6, 0.f}});
			w.fx(6, {{TF_FTYPE, FK_MS20}, {TF_CUTOFF, 0.42f}, {TF_RESO, 0.75f}, {TF_FENV, 0.75f}, {TF_FDEC, 0.25f}, {TF_DRIVE, 0.45f},
			         {TF_DUCK, 0.5f}, {TF_ECHO, 0.15f}});
			w.sound(7, "PERC", I78_CL, 0.32f, 0.7f, {{TP_TUNE, 0.5f}});
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.45f}, {M_VERB_SIZE, 0.45f}, {M_GLUE, 0.35f}});
			w.alt(6, {{TP_TUNE, 0.42f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...");
			w.steps(2, "x...xo..x...xo..").late(2, 2);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "...x.....x....x.").prob(4, 14, 60);
			w.steps(5, ".......x..x.....");
			w.steps(6, "xxX.xX.xxX.xx.Xx")
			    .lock(6, 2, TP_TUNE, 0.42f).lock(6, 5, TP_TUNE, 0.36f).lock(6, 9, TP_TUNE, 0.42f)
			    .lock(6, 11, TP_TUNE, 0.25f).lock(6, 14, TP_TUNE, 0.48f).lock(6, 15, TP_TUNE, 0.36f);
			w.euclid(7, 16, 3, 1, 80);
			break;

		case 23:  // DISCO: 120. A round kick, a snare with its body, the open hat on
			// every off-beat, a tambourine, congas, a cowbell, claves, and an
			// FM bass in octaves ducking a little.
			w.sound(0, "KICK", I808_BD, 0.84f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.4f}, {TP_C1, 0.5f}, {TP_C2, 0.5f}});
			w.sound(1, "SNARE", I909_SD, 0.58f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.45f}, {TP_C1, 0.55f}, {TP_C2, 0.45f}});
			w.fx(1, {{TF_VERB, 0.25f}});
			w.sound(2, "HAT O", I808_OH, 0.46f, 0.42f, {{TP_TUNE, 0.58f}, {TP_DECAY, 0.3f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(3, "TAMB", I78_TB, 0.42f, 0.62f, {{TP_DECAY, 0.4f}});
			w.sound(4, "CONGA", I808_HC, 0.44f, 0.32f, {{TP_TUNE, 0.5f}});
			w.fx(4, {{TF_VERB, 0.12f}});
			w.sound(5, "COWBELL", I808_CB, 0.28f, 0.68f);
			w.sound(6, "CLAVES", I808_CL, 0.32f, 0.36f);
			w.sound(7, "BASS", ISYN_FM, 0.6f, 0.5f,
			        {{TP_TUNE, 0.24f}, {TP_DECAY, 0.35f}, {TP_C1, 0.3f}, {TP_C2, 0.4f}, {TP_X1, 0.1f}, {TP_X2, 0.2f}, {TP_X3, 0.2f}, {TP_X4, 0.3f}});
			w.fx(7, {{TF_FTYPE, FK_SEM}, {TF_CUTOFF, 0.55f}, {TF_RESO, 0.25f}, {TF_FENV, 0.55f}, {TF_FDEC, 0.25f}, {TF_DUCK, 0.4f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.3f}, {M_TAPE, 0.15f}});
			w.alt(2, {{TP_DECAY, 0.5f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...");
			w.steps(2, "..x...x...x...x.");
			w.steps(3, "oxoxoxoxoxoxoxox").late(3, 2);
			w.steps(4, "...x..x....x.x..").late(4, 2);
			w.steps(5, "..........x.....").cond(5, 10, ratioCond(1, 2));
			w.steps(6, "x..x..x...x..x..").probBelow(6, 100, 70);
			w.steps(7, "x.x.x.x.x.x.x.x.").lock(7, 2, TP_TUNE, 0.32f).lock(7, 6, TP_TUNE, 0.32f).lock(7, 10, TP_TUNE, 0.32f)
			    .lock(7, 14, TP_TUNE, 0.32f);
			break;

		case 24:  // AFRO: afro house, 122. A deep kick, a rim, shaker sixteenths, the
			// djembe (tone and slap), a conga, claves on a Euclid, a hat late, a
			// log drum (FM, short and pitched) ducking under the kick.
			{
				const int DJ = acousticInstrument(acoustic::DJEMBE);
				w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.38f}, {TP_DECAY, 0.55f}, {TP_C1, 0.45f}, {TP_C2, 0.45f}});
				w.sound(1, "RIM", I808_RS, 0.4f, 0.58f);
				w.fx(1, {{TF_ECHO, 0.2f}, {TF_VERB, 0.15f}});
				w.sound(2, "SHAKER", acousticInstrument(acoustic::SHAKER), 0.44f, 0.64f, {{TP_DECAY, 0.25f}});
				w.sound(3, "DJ TONE", DJ, 0.56f, 0.36f, {{TP_TUNE, 0.55f}, {TP_C2, 0.5f}});
				w.fx(3, {{TF_DUCK, 0.3f}, {TF_VERB, 0.12f}});
				w.sound(4, "DJ SLAP", DJ, 0.48f, 0.68f, {{TP_TUNE, 0.55f}, {TP_C2, 0.95f}});
				w.sound(5, "CONGA", I808_LC, 0.5f, 0.3f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.55f}});
				w.sound(6, "CLAVES", acousticInstrument(acoustic::CLAVES), 0.34f, 0.72f);
				w.sound(7, "LOG", ISYN_FM, 0.58f, 0.5f,
				        {{TP_TUNE, 0.3f}, {TP_DECAY, 0.3f}, {TP_C1, 0.35f}, {TP_C2, 0.55f}, {TP_X1, 0.1f}, {TP_X2, 0.2f}, {TP_X3, 0.15f}, {TP_X4, 0.2f}});
				w.fx(7, {{TF_DUCK, 0.6f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.6f}});
				w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.5f}, {M_GLUE, 0.3f}, {M_SC_RELEASE, 0.35f}});
				w.alt(3, {{TP_C2, 0.1f}});
				w.steps(0, "X...X...X...X...");
				w.steps(1, "...x..x....x..x.").late(1, 2);
				w.steps(2, "xoxoxoxoxoxoxoxo").late(2, 3).probBelow(2, 64, 85);
				w.steps(3, "x.....x...x..x..").late(3, 2);
				w.steps(4, "...x.......x...x").cond(4, 15, ratioCond(2, 2));
				w.steps(5, "......x.x.....x.").late(5, 2);
				w.euclid(6, 16, 5, 0, 85);
				w.steps(7, "..x..x....x..x..").lock(7, 5, TP_TUNE, 0.36f).lock(7, 13, TP_TUNE, 0.25f);
			}
			break;

		case 25:  // JUNGLE: 170. A break played by hand: kick and snare chopped, ghost
			// snares, ratchets at the end of four bars, a ride, a tom fill, a long
			// sub with its pitch falling, in a short room.
			w.sound(0, "KICK", I909_BD, 0.84f, 0.5f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.3f}, {TP_C1, 0.65f}, {TP_C2, 0.55f}});
			w.sound(1, "SNARE", I808_SD, 0.64f, 0.5f, {{TP_TUNE, 0.6f}, {TP_C1, 0.55f}, {TP_C2, 0.8f}});
			w.fx(1, {{TF_VERB, 0.2f}, {TF_CRUSH, 0.15f}, {TF_DRIVE, 0.2f}});
			w.sound(2, "GHOST", I808_SD, 0.4f, 0.56f, {{TP_TUNE, 0.65f}, {TP_C2, 0.6f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.45f}});
			w.sound(3, "HAT", I606_CH, 0.42f, 0.62f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(4, "RIDE", I606_CY, 0.28f, 0.38f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.45f}});
			w.sound(5, "TOM", I808_MT, 0.46f, 0.66f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.4f}});
			w.sound(6, "PERC", I78_RS, 0.32f, 0.3f);
			w.fx(6, {{TF_ECHO, 0.3f}});
			w.sound(7, "SUB", I808_BD, 0.66f, 0.5f, {{TP_TUNE, 0.3f}, {TP_DECAY, 0.9f}, {TP_C1, 0.2f}, {TP_C2, 0.2f}});
			w.fx(7, {{TF_PENV, 0.35f}, {TF_PTIME, 0.6f}, {TF_DUCK, 0.6f}, {TF_DRIVE, 0.25f}});
			w.machine({{M_ECHO_TIME, 2.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.4f}, {M_TAPE, 0.2f}, {M_SC_RELEASE, 0.25f}});
			w.steps(0, "X.x.......x.....X.x.......x..x..");
			w.steps(1, "....X.......X.......X.......X...").ratchet(1, 28, 2).cond(1, 28, ratioCond(2, 2));
			w.steps(2, ".-.....-.-....-..-.....-.-.-..-.").probBelow(2, 40, 70);
			w.steps(3, "x.x.x.x.x.x.x.x.").on(3, 7, 40).on(3, 15, 40);
			w.steps(4, "x...x...x...x...");
			w.steps(5, "..............................xx").cond(5, 30, COND_FILL).cond(5, 31, COND_FILL);
			w.steps(6, "......x.......x.").cond(6, 14, ratioCond(1, 2));
			w.steps(7, "x.........................x.....");
			break;

		case 26:  // BREAKS: breakbeat, 130. A syncopated kick, a snare on 2 and 4
			// with a ghost, swung hats, the open hat, a clap, a tambourine, a stab,
			// a bass ducking under the kick.
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.4f}, {TP_C1, 0.6f}, {TP_C2, 0.55f}});
			w.fx(0, {{TF_DRIVE, 0.2f}});
			w.sound(1, "SNARE", I909_SD, 0.62f, 0.5f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.45f}, {TP_C1, 0.55f}, {TP_C2, 0.7f}});
			w.fx(1, {{TF_VERB, 0.22f}, {TF_DRIVE, 0.2f}});
			w.sound(2, "HAT C", I808_CH, 0.44f, 0.6f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(3, "HAT O", I808_OH, 0.4f, 0.4f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.35f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(4, "CLAP", I808_CP, 0.44f, 0.46f);
			w.fx(4, {{TF_VERB, 0.25f}});
			w.sound(5, "TAMB", I78_TB, 0.34f, 0.66f, {{TP_DECAY, 0.4f}});
			w.sound(6, "STAB", ISYN_FM, 0.34f, 0.36f,
			        {{TP_TUNE, 0.55f}, {TP_DECAY, 0.3f}, {TP_C1, 0.55f}, {TP_C2, 0.6f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.3f}, {TP_X4, 0.3f}});
			w.fx(6, {{TF_ECHO, 0.4f}, {TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.62f}, {TF_RESO, 0.3f}});
			w.sound(7, "BASS", ISYN_FM, 0.6f, 0.5f,
			        {{TP_TUNE, 0.22f}, {TP_DECAY, 0.4f}, {TP_C1, 0.25f}, {TP_C2, 0.4f}, {TP_X1, 0.1f}, {TP_X2, 0.2f}, {TP_X3, 0.3f}, {TP_X4, 0.4f}});
			w.fx(7, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.48f}, {TF_RESO, 0.3f}, {TF_DUCK, 0.6f}, {TF_DRIVE, 0.3f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.35f}});
			w.steps(0, "X.....x...X..x..");
			w.steps(1, "....X.......X...").on(1, 7, 40).on(1, 15, 64).cond(1, 15, COND_FILL);
			w.steps(2, "x.xoxo.ox.xox.xo").late(2, 3);
			w.steps(3, "......x.........").cond(3, 6, ratioCond(1, 2));
			w.steps(4, "....x.......x...").prob(4, 12, 50);
			w.steps(5, "..x...x...x...x.");
			w.steps(6, "...x..........x.").cond(6, 14, ratioCond(2, 2));
			w.steps(7, "x.....x...x..x..");
			break;

		case 27:  // GARAGE: UK garage, 132. The two-step kick, a rim and a clap on 2
			// and 4, shuffled hats (every other one late), a shaker, the open
			// hat, a stab in the echo, a bass ducking under the kick.
			w.sound(0, "KICK", I909_BD, 0.85f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.4f}, {TP_C1, 0.5f}, {TP_C2, 0.5f}});
			w.sound(1, "CLAP", I808_CP, 0.54f, 0.48f);
			w.fx(1, {{TF_VERB, 0.25f}});
			w.sound(2, "RIM", I909_RS, 0.42f, 0.56f);
			w.sound(3, "HAT", I808_CH, 0.44f, 0.6f, {{TP_TUNE, 0.62f}, {TP_DECAY, 0.25f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(4, "HAT O", I808_OH, 0.38f, 0.4f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.3f}});
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(5, "SHAKER", I78_MA, 0.36f, 0.66f, {{TP_DECAY, 0.4f}});
			w.sound(6, "STAB", ISYN_FM, 0.34f, 0.36f,
			        {{TP_TUNE, 0.5f}, {TP_DECAY, 0.35f}, {TP_C1, 0.45f}, {TP_C2, 0.65f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.3f}, {TP_X4, 0.4f}});
			w.fx(6, {{TF_ECHO, 0.4f}, {TF_VERB, 0.2f}, {TF_FTYPE, FK_BP}, {TF_CUTOFF, 0.6f}});
			w.sound(7, "BASS", ISYN_FM, 0.62f, 0.5f,
			        {{TP_TUNE, 0.22f}, {TP_DECAY, 0.5f}, {TP_C1, 0.3f}, {TP_C2, 0.45f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.4f}, {TP_X4, 0.6f}});
			w.fx(7, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.5f}, {TF_DUCK, 0.6f}, {TF_DRIVE, 0.3f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.3f}});
			w.steps(0, "X......x...x....");
			w.steps(1, "....x.......x...");
			w.steps(2, "....x.......x..x").prob(2, 15, 50);
			w.steps(3, "x.xxx..xx.xxx..x").late(3, 4);
			w.steps(4, "......x.......x.").prob(4, 14, 60);
			w.steps(5, "oxoxoxoxoxoxoxox").late(5, 4);
			w.steps(6, "...x.......x....").cond(6, 11, ratioCond(1, 2));
			w.steps(7, "x.....x...x..x..");
			break;

		case 28:  // TRAP: 140, half-time. A long 808 boom (sliding in locks), the
			// clap and the snare on 3, hats with rolls (ratchets), the open hat, a
			// rim, a cowbell, a perc in the echo.
			w.sound(0, "808", I808_BD, 0.8f, 0.5f, {{TP_TUNE, 0.38f}, {TP_DECAY, 0.85f}, {TP_C1, 0.3f}, {TP_C2, 0.3f}});
			w.fx(0, {{TF_DRIVE, 0.35f}});
			w.sound(1, "CLAP", I808_CP, 0.56f, 0.48f);
			w.fx(1, {{TF_VERB, 0.2f}});
			w.sound(2, "SNARE", I606_SD, 0.5f, 0.52f, {{TP_TUNE, 0.55f}});
			w.sound(3, "HAT", I808_CH, 0.44f, 0.6f, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.2f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.62f}});
			w.sound(4, "HAT O", I808_OH, 0.36f, 0.4f, {{TP_TUNE, 0.62f}, {TP_DECAY, 0.3f}});
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(5, "RIM", I808_RS, 0.36f, 0.66f);
			w.sound(6, "COWBELL", I808_CB, 0.26f, 0.34f);
			w.fx(6, {{TF_ECHO, 0.25f}});
			w.sound(7, "PERC", ISYN_FM, 0.32f, 0.62f,
			        {{TP_TUNE, 0.7f}, {TP_DECAY, 0.2f}, {TP_C1, 0.5f}, {TP_C2, 0.5f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.2f}, {TP_X4, 0.3f}});
			w.fx(7, {{TF_ECHO, 0.4f}});
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.3f}});
			w.steps(0, "X......x..x.....X.........x..x..").lock(0, 10, TP_TUNE, 0.45f).lock(0, 29, TP_TUNE, 0.32f);
			w.steps(1, "........x...............x.......");
			w.steps(2, "........x...............x......o");
			w.steps(3, "x.x.x.x.x.x.x.xxx.x.xx..x.x.xxxx").ratchet(3, 6, 3).ratchet(3, 14, 2).ratchet(3, 21, 4).ratchet(3, 30, 3);
			w.steps(4, "......................x.........");
			w.steps(5, "...x.......x...........x......x.").prob(5, 30, 50);
			w.steps(6, "..............x.........").cond(6, 14, ratioCond(1, 2));
			w.steps(7, ".....x............x.....").prob(7, 18, 60);
			break;

		case 29:  // DEMBOW: reggaeton, 96. The kick on the beat, the snare on the
			// dembow (the 3-3-2 against it), a rim, hats, a tambourine, congas, a
			// guiro, a sub boom ducking under the kick.
			w.sound(0, "KICK", I808_BD, 0.84f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.5f}, {TP_C1, 0.45f}, {TP_C2, 0.4f}});
			w.sound(1, "SNARE", I808_SD, 0.58f, 0.5f, {{TP_TUNE, 0.55f}, {TP_C1, 0.45f}, {TP_C2, 0.65f}});
			w.fx(1, {{TF_VERB, 0.15f}});
			w.sound(2, "RIM", I808_RS, 0.4f, 0.56f);
			w.sound(3, "HAT", I808_CH, 0.42f, 0.62f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.58f}});
			w.sound(4, "TAMB", I78_TB, 0.34f, 0.66f, {{TP_DECAY, 0.35f}});
			w.sound(5, "CONGA", I808_MC, 0.46f, 0.34f, {{TP_TUNE, 0.5f}});
			w.sound(6, "GUIRO", I78_GU, 0.34f, 0.3f);
			w.sound(7, "SUB", I808_BD, 0.6f, 0.5f, {{TP_TUNE, 0.32f}, {TP_DECAY, 0.75f}, {TP_C1, 0.2f}, {TP_C2, 0.2f}});
			w.fx(7, {{TF_DUCK, 0.5f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.3f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "...x..x....x..x.");
			w.steps(2, "...x..x....x..x.").probBelow(2, 100, 60);
			w.steps(3, "x.x.x.x.x.x.x.x.");
			w.steps(4, "....x.......x...");
			w.steps(5, "......x.x.....x.").late(5, 2);
			w.steps(6, "..x.......x.....").cond(6, 10, ratioCond(1, 2));
			w.steps(7, "x.......x.......");
			break;

		case 30:  // BOOMBAP: hip-hop, 90. A dusty kick (crushed), a snare with its
			// grit, swung hats, the open hat, a rim, a shaker, keys (an FM bell)
			// in the echo, tape over everything.
			w.sound(0, "KICK", I909_BD, 0.84f, 0.5f, {{TP_TUNE, 0.4f}, {TP_DECAY, 0.4f}, {TP_C1, 0.35f}, {TP_C2, 0.4f}});
			w.fx(0, {{TF_CRUSH, 0.25f}, {TF_BITS, 0.25f}, {TF_DRIVE, 0.25f}});
			w.sound(1, "SNARE", I909_SD, 0.62f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.5f}, {TP_C1, 0.45f}, {TP_C2, 0.65f}});
			w.fx(1, {{TF_CRUSH, 0.3f}, {TF_BITS, 0.3f}, {TF_VERB, 0.18f}});
			w.sound(2, "HAT", I808_CH, 0.65f, 0.6f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.3f}});  // (v10) 0.42
			w.fx(2, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.97f}, {TF_CRUSH, 0.2f}});  // (v10) 0.75 closed the hats: -65.9 / -55.9 LUFS
			w.sound(3, "HAT O", I808_OH, 0.34f, 0.4f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.35f}});
			w.fx(3, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.95f}});
			w.sound(4, "RIM", I78_RS, 0.36f, 0.64f);
			w.sound(5, "SHAKER", I78_MA, 0.32f, 0.36f, {{TP_DECAY, 0.4f}});
			w.sound(6, "KEYS", ISYN_FM, 0.36f, 0.5f,
			        {{TP_TUNE, 0.6f}, {TP_DECAY, 0.55f}, {TP_C1, 0.3f}, {TP_C2, 0.5f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.1f}, {TP_X4, 0.5f}});
			w.fx(6, {{TF_ECHO, 0.35f}, {TF_VERB, 0.25f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.65f}});
			w.sound(7, "SUB", I808_BD, 0.56f, 0.5f, {{TP_TUNE, 0.32f}, {TP_DECAY, 0.7f}, {TP_C1, 0.2f}, {TP_C2, 0.2f}});
			w.fx(7, {{TF_DUCK, 0.4f}});
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.35f}, {M_ECHO_TONE, 0.35f}, {M_VERB_SIZE, 0.35f}, {M_TAPE, 0.45f}, {M_GLUE, 0.35f}});
			w.steps(0, "X.........x.x...X.....x...x.....");
			w.steps(1, "....X.......X.......X.......X..o");
			w.steps(2, "x.x.x.x.x.x.xo..").late(2, 5);
			w.steps(3, "..............x.").cond(3, 14, ratioCond(1, 2));
			w.steps(4, ".......x.......x").prob(4, 15, 50);
			w.steps(5, "oxoxoxoxoxoxoxox").late(5, 5).probBelow(5, 64, 70);
			w.steps(6, "x.......................x.......").lock(6, 24, TP_TUNE, 0.52f);
			w.steps(7, "x.........x.....x.....x.........");
			break;

		case 31:  // LOFI: lo-fi, 80. A soft kick, a rim and a snare brushed, hats
			// far back and late, a shaker, keys and a bell in a dark echo, a sub,
			// the tape worn and the bits crushed.
			w.sound(0, "KICK", I78_BD, 0.84f, 0.5f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.55f}});
			w.fx(0, {{TF_CRUSH, 0.2f}, {TF_BITS, 0.2f}});
			w.sound(1, "SNARE", I78_SD, 0.5f, 0.5f);
			w.fx(1, {{TF_VERB, 0.25f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.7f}, {TF_CRUSH, 0.25f}});
			w.sound(2, "RIM", I808_RS, 0.34f, 0.6f);
			w.fx(2, {{TF_ECHO, 0.25f}});
			w.sound(3, "HAT", I78_HH, 0.36f, 0.62f);
			w.fx(3, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.95f}});  // (v10) 0.7 closed the hat: -62.9 LUFS
			w.sound(4, "SHAKER", acousticInstrument(acoustic::SHAKER), 0.3f, 0.36f, {{TP_DECAY, 0.3f}});
			w.sound(5, "KEYS", ISYN_FM, 0.36f, 0.42f,
			        {{TP_TUNE, 0.58f}, {TP_DECAY, 0.65f}, {TP_C1, 0.25f}, {TP_C2, 0.4f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.1f}, {TP_X4, 0.6f}});
			w.fx(5, {{TF_ECHO, 0.4f}, {TF_VERB, 0.35f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.6f}});
			w.sound(6, "BELL", acousticInstrument(acoustic::KALIMBA), 0.34f, 0.66f);
			w.fx(6, {{TF_ECHO, 0.35f}, {TF_VERB, 0.3f}});
			w.sound(7, "SUB", I808_BD, 0.54f, 0.5f, {{TP_TUNE, 0.3f}, {TP_DECAY, 0.75f}, {TP_C1, 0.2f}, {TP_C2, 0.2f}});
			w.fx(7, {{TF_DUCK, 0.35f}});
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.5f}, {M_ECHO_TONE, 0.3f}, {M_VERB_SIZE, 0.55f}, {M_VERB_TONE, 0.35f},
			           {M_TAPE, 0.6f}, {M_GLUE, 0.3f}});
			w.steps(0, "X.......x.x.....X.........x.....");
			w.steps(1, "....x.......x.......x.......x...");
			w.steps(2, ".......x.........x.....x........").probBelow(2, 100, 70);
			w.steps(3, "x.x.x.x.x.x.x.x.").late(3, 6).probBelow(3, 100, 85);
			w.steps(4, "..o...o...o...o.").late(4, 5);
			w.steps(5, "x...............x.......").lock(5, 16, TP_TUNE, 0.5f);
			w.steps(6, "......x.........x.....x.........").probBelow(6, 100, 60);
			w.steps(7, "x.......x.x.....x.........x.....");
			break;
	}
	// ENERGY by track (26/10/2026): a kit's kick (the side chain's source
	// track, track 1) stays as written whatever ENERGY does.
	p.track[kitKickTrack(k)].emode = EM_OFF;
	kitTrim(index, k);
}

/// (2026-11-17, crash test) The kits brought within 6 LU of each other
/// (10.3 LU apart before, measured with their pattern at ENERGY 0.5): each
/// kit's LEVELs moved by its trim. What a patch already holds is the hand's;
/// a kit loaded (Browse, GEN, the sound library) has them.
/// (lot 0812, kits) The balance of the psy, techno and hard kits, in dB on
/// each track's LEVEL after the kit's trim (LEVEL stops at 1): in the psy and
/// techno kits the loudest snare / clap and hat 8 to 10 LU under the kick (they
/// were 13 to 23 LU under it: tools/lot0812_cat_rythme.cpp, 145 bpm, each track
/// alone after its level, rapports/lot0812_kits/); in the hard kits the kick 0
/// to 2 LU under the mix (it was 3.5 to 6.7 LU under it), the rest lowered
/// rather than all raised. A kit where the snare could not climb so far (its
/// LEVEL at 1) has its kick lowered a little. Before: every track as written.
struct KitBalance {
	int kit;
	float db[kTracks];
};
inline constexpr KitBalance kKitBalance[] = {
    {kKitForest, {-1.0f, 8.3f, 1.0f, 1.0f, 0.f, 0.f, 0.f, 0.f}},       // the clap 19.1 LU under the kick, the open hat 10.8
    {kKitNight, {-3.3f, 8.6f, 1.8f, 1.8f, 0.f, 0.f, 0.f, 0.f}},        // the new kick (PSY LONG) 3.3 dB down; snare 14.2 under the old 909
    {4 /* MICRO */, {0.f, 0.f, 6.0f, 0.f, 0.f, 0.f, 0.f, 11.9f}},      // clap 20.9, hat 15.0
    {kKitGlitch, {0.f, 0.f, 11.8f, 0.f, 0.f, 0.f, 10.8f, 0.f}},        // clap 22.2, tick 23.2 (with the old kick)
    {kKitMixte, {-2.4f, 10.1f, 2.2f, 0.f, 0.f, 0.f, 0.f, 0.f}},        // clap 22.5, open hat 13.6
    {kKitTrance, {-1.3f, 10.0f, 4.2f, 4.2f, 0.f, 0.f, 0.f, 0.f}},      // clap 16.7, hats 9.9 (under the old 909)
    {kKitFullon, {0.f, 10.5f, 3.7f, 3.7f, 0.f, 0.f, 0.f, 0.f}},        // clap 19.2, hats 12.4
    {kKitDarkpsy, {0.f, 10.2f, 8.4f, 8.4f, 0.f, 0.f, 0.f, 0.f}},       // snare 18.8, hats 17.0
    {kKitHitech, {0.f, 9.3f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f}},           // clap 18.3 (hats 9.5: kept)
    {kKitTechno, {0.f, 6.8f, 4.4f, 4.4f, 0.f, 0.f, 0.f, 0.f}},         // clap 13.0, hats 10.6 (under the old 909)
    {14 /* MINIMAL */, {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 11.3f, 3.9f}},   // clap 18.2, hat 10.6
    {kKitAcid, {0.f, 7.5f, 4.2f, 4.2f, 0.f, 0.f, 0.f, 0.f}},           // clap 13.9, hats 10.6
    {kKitHardtech, {0.f, 0.f, 12.2f, 8.6f, 8.6f, 0.f, 0.f, 0.f}},      // clap 19.7, hats 15.3
    {kKitFreetek, {0.f, 2.6f, 2.6f, 0.f, 0.f, 0.f, 2.6f, 10.3f}},      // clap 19.3, hats 11.6
    {kKitGabber, {4.f, -1.f, 1.f, 1.f, -3.f, -3.f, -6.f, -6.f}},       // the kick 6.7 LU under the mix (HARDTAIL's tail +3 dB in all)
    {kKitHardstyl, {0.f, 0.f, -3.f, -3.f, -3.f, 0.f, -3.f, -3.f}},     // 3.5 (its kick, HARDTAIL, +4 dB as a voice)
    {kKitTribe, {2.5f, 3.f, 6.f, 6.f, -5.f, -5.f, -5.f, 0.f}},         // 4.6; its hats 24 LU under the kick
    {kKitRumble, {3.f, -5.f, 2.f, 4.f, -5.f, 4.f, -5.f, -5.f}},        // 5.5
    {kKitIndus, {2.5f, -5.f, 1.f, 0.f, 0.f, -5.f, -5.f, -5.f}},        // 4.6
};

inline void kitTrim(int index, KitSound& k) {
	if (index >= 0 && index < kKits) {
		float g = std::pow(10.f, kKitTrimDb[index] / 40.f);  // LEVEL is a square law (levelGain)
		for (int t = 0; t < kTracks; t++) {
			float& l = k.params[trackParam(t, TP_LEVEL)];
			l = l * g < 0.f ? 0.f : (l * g > 1.f ? 1.f : l * g);
		}
		for (const KitBalance& b : kKitBalance)  // (lot 0812, kits)
			if (b.kit == index)
				for (int t = 0; t < kTracks; t++) {
					float& l = k.params[trackParam(t, TP_LEVEL)];
					float v = l * std::pow(10.f, b.db[t] / 40.f);
					l = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
				}
	}
}

}  // namespace foret
