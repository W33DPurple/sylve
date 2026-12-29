#pragma once
// FORÊT — thirty-eight drum boxes and drum synthesizers (lot 2412, 2026-12-24): the Vermona DRM1, the
// Korg Mini Pops 7, ER-1 and KPR-77, the Boss DR-110, the SOMA Pulsar-23, the Tama Techstar TS-305;
// then the Elektron Machinedrum (four families: TRX, EFM, E12, P-I) and Analog Rytm, the Nord Drum, the
// Korg Volca Kick and Volca Beats. (lot 2512) The Jomox XBase 09, the Erica Synths Perkons, the Ciat-Lonbarde
// Plumbutter, the hard box, the Oberheim DMX; and what the Machinedrum and the Rytm had left out (Plus.hpp), after them all
// in the numbers but with their boxes in the lists (kRuns). (lot 2512c) Six boxes no one sells: valves, a rewired
// memory, a mouth, a vactrol's gate, a mesh of points, motors and relays. (lot 2512d) Eight more, matters and places: water,
// glass, paper, wires, the telephone, the radio between its stations, the animals, the hands and heels of flamenco.
// (lot 2612) Six more: the drum synthesizers of 1976, feedback, a prepared piano, scrap, the rooms of 1980 behind their gate, a swarm.
// Pure C++17, no Rack: tests/moteurs/boites.cpp includes this file alone.
//
// Each box has its file: its sources, its voices (one line each: the number, the name on the display,
// its fine family, its pitch at the middle of TUNE and TUNE's travel in semitones either way (0 = no
// pitch), its level, its controls, their first values, its long name), then its sound, read inside
// Voice below. The order of BOITES is saved in patches (through perc::Kind): a new box goes at the end.
#include "Commun.hpp"
#include "../../../core/MuLaw.hpp"  // the DMX's 8 bits

#include "Vermona.hpp"
#include "MiniPops.hpp"
#include "Er1.hpp"
#include "Dr110.hpp"
#include "Pulsar23.hpp"
#include "Kpr77.hpp"
#include "Techstar.hpp"
#include "MdTrx.hpp"
#include "MdEfm.hpp"
#include "MdE12.hpp"
#include "MdPi.hpp"
#include "Rytm.hpp"
#include "Nord.hpp"
#include "VolcaKick.hpp"
#include "VolcaBeats.hpp"
#include "Plus.hpp"
#include "XBase.hpp"
#include "Perkons.hpp"
#include "Plumbutter.hpp"
#include "Hard.hpp"
#include "Dmx.hpp"
#include "Tubes.hpp"
#include "Bent.hpp"
#include "Mouth.hpp"
#include "Vactrol.hpp"
#include "Mesh.hpp"
#include "Motors.hpp"
#include "Water.hpp"
#include "Glass.hpp"
#include "Paper.hpp"
#include "Wires.hpp"
#include "Phone.hpp"
#include "Radio.hpp"
#include "Fauna.hpp"
#include "Palmas.hpp"
#include "Disco.hpp"
#include "Larsen.hpp"
#include "Prepared.hpp"
#include "Scrap.hpp"
#include "Gated.hpp"
#include "Swarm.hpp"
#include "Tr707.hpp"

#define BOITES_2412(X) \
	BOITE_VERMONA(X) \
	BOITE_MINIPOPS(X) \
	BOITE_ER1(X) \
	BOITE_DR110(X) \
	BOITE_PULSAR(X) \
	BOITE_KPR(X) \
	BOITE_TAMA(X) \
	BOITE_MD_TRX(X) \
	BOITE_MD_EFM(X) \
	BOITE_MD_E12(X) \
	BOITE_MD_PI(X) \
	BOITE_RYTM(X) \
	BOITE_NORD(X) \
	BOITE_VOLCA_K(X) \
	BOITE_VOLCA_B(X)
#define BOITES_2512C(X) \
	BOITE_TUBES(X) \
	BOITE_BENT(X) \
	BOITE_MOUTH(X) \
	BOITE_VACTROL(X) \
	BOITE_MESH(X) \
	BOITE_MOTORS(X)
#define BOITES_2512D(X) \
	BOITE_WATER(X) \
	BOITE_GLASS(X) \
	BOITE_PAPER(X) \
	BOITE_WIRES(X) \
	BOITE_PHONE(X) \
	BOITE_RADIO(X) \
	BOITE_FAUNA(X) \
	BOITE_PALMAS(X)
#define BOITES_2612(X) \
	BOITE_DISCO(X) \
	BOITE_LARSEN(X) \
	BOITE_PREPARED(X) \
	BOITE_SCRAP(X) \
	BOITE_GATED(X) \
	BOITE_SWARM(X)
#define BOITES_2812(X) \
	BOITE_TR707(X)
/// (lot 2512) The late ones: in the voices of FORÊT they come after the percussion of the world (Perc.hpp).
#define BOITES_2512(X) \
	BOITE_MD_PLUS(X) \
	BOITE_AR_PLUS(X) \
	BOITE_XBASE(X) \
	BOITE_PERKONS(X) \
	BOITE_PLUMB(X) \
	BOITE_HARD(X) \
	BOITE_DMX(X) \
	BOITES_2512C(X) \
	BOITES_2512D(X) \
	BOITES_2612(X) \
	BOITES_2812(X)
#define BOITES(X) \
	BOITES_2412(X) \
	BOITES_2512(X)
#define BOITE_OUVRE(...) __VA_ARGS__
#define BOITE_ID(id, court, son, hz, demi, niveau, noms, init, titre) id,

namespace foret {
namespace boites {

enum Kind { BOITES(BOITE_ID) kKinds };

/// The boxes, for the lists by machine (Sounds.hpp).
constexpr int kBoxes = 38;
constexpr const char* kBoxName[kBoxes] = {"DRM1", "MINIPOPS", "ER-1", "DR-110", "PULSAR23", "KPR-77", "TECHSTAR",
                                       "MACHDRUM", "RYTM", "NORDDRUM", "VOLCA K", "VOLCA B", "XBASE", "PERKONS", "PLUMBUTT", "HARDCORE", "DMX",
                                       "TUBES", "BENT", "MOUTH", "VACTROL", "MESH", "MOTORS",
                                       "WATER", "GLASS", "PAPER", "WIRES", "PHONE", "RADIO", "FAUNA", "PALMAS",
                                       "DISCO", "LARSEN", "PREPARED", "SCRAP", "GATED", "SWARM", "TR-707"};
constexpr const char* kBoxLong[kBoxes] = {"Vermona DRM1", "Korg Mini Pops 7", "Korg ER-1", "Boss DR-110", "SOMA Pulsar-23", "Korg KPR-77", "Tama Techstar",
                                       "Elektron Machinedrum", "Elektron Analog Rytm", "Nord Drum", "Korg Volca Kick", "Korg Volca Beats",
                                       "Jomox XBase 09", "Erica Synths Perkons", "Ciat-Lonbarde Plumbutter", "Hardcore (the studio's clippers)", "Oberheim DMX",
                                       "Tubes (a box of valves of 1959)", "Bent (a rewired sample memory)", "Mouth (beatbox)", "Vactrol (gates of light)", "Mesh (a skin, a gong, a sheet)", "Motors (relays, steppers, solenoids)",
                                       "Water (bubbles, drops, a stream)", "Glass (goblets, a pane, shards)", "Paper (a carton, sheets, tape)", "Wires (what falls along a cable)",
                                       "Phone (a telephone and its exchange)", "Radio (between the stations)", "Fauna (who plays in a forest)", "Palmas (hands, heels, a chest)",
                                       "Disco (the drum synthesizers of 1976)", "Larsen (drums made of feedback)", "Prepared (a piano with bolts in its strings)", "Scrap (a breaker's yard)", "Gated (the rooms of 1980, shut)", "Swarm (seven tones that listen to one another)", "Roland TR-707"};

/// The engine a voice runs on: its box, the Machinedrum's four families apart, the late voices of the
/// Machinedrum and the Rytm.
enum Part { PT_VERMONA, PT_MINIPOPS, PT_ER1, PT_DR110, PT_PULSAR, PT_KPR, PT_TAMA, PT_TRX, PT_EFM, PT_E12, PT_PI, PT_RYTM, PT_NORD, PT_VOLCAK, PT_VOLCAB,
            PT_PLUS, PT_XBASE, PT_PERKONS, PT_PLUMB, PT_HARD, PT_DMX, PT_TUBES, PT_BENT, PT_MOUTH, PT_VACTROL, PT_MESH, PT_MOTORS,
            PT_WATER, PT_GLASS, PT_PAPER, PT_WIRES, PT_PHONE, PT_RADIO, PT_FAUNA, PT_PALMAS,
            PT_DISCO, PT_LARSEN, PT_PREPARED, PT_SCRAP, PT_GATED, PT_SWARM, PT_707 };
/// The runs of the list: from this voice on, that box, that engine.
struct Run {
	int first, box, part;
};
constexpr Run kRuns[] = {
	{DRM_KICK, 0, PT_VERMONA}, {MP_KICK, 1, PT_MINIPOPS}, {ER_KICK, 2, PT_ER1}, {DR_BD, 3, PT_DR110}, {P23_BD, 4, PT_PULSAR}, {KPR_BD, 5, PT_KPR}, {TS_KICK, 6, PT_TAMA},
	{MD_BD, 7, PT_TRX}, {EFM_BD, 7, PT_EFM}, {E12_BD, 7, PT_E12}, {PI_BD, 7, PT_PI}, {AR_BDHD, 8, PT_RYTM}, {ND_KICK, 9, PT_NORD}, {VK_KICK, 10, PT_VOLCAK}, {VB_KICK, 11, PT_VOLCAB},
	{E12_CP, 7, PT_E12}, {PI_RS, 7, PT_PLUS}, {AR_BDAC, 8, PT_PLUS}, {XB_BD, 12, PT_XBASE}, {PK_FOLD, 13, PT_PERKONS}, {PB_GONG, 14, PT_PLUMB}, {HC_GAB, 15, PT_HARD}, {DMX_BD, 16, PT_DMX},
	{TB_KICK, 17, PT_TUBES}, {BN_BD, 18, PT_BENT}, {MT_KICK, 19, PT_MOUTH}, {LG_THUD, 20, PT_VACTROL}, {MS_KICK, 21, PT_MESH}, {MO_STEP, 22, PT_MOTORS},
	{WTR_KICK, 23, PT_WATER}, {GLS_JAR, 24, PT_GLASS}, {PAP_BOX, 25, PT_PAPER}, {WIR_KICK, 26, PT_WIRES}, {PHO_STEP, 27, PT_PHONE}, {RAD_TWEK, 28, PT_RADIO}, {FAU_GROU, 29, PT_FAUNA}, {PAL_HEEL, 30, PT_PALMAS},
	{DSC_KICK, 31, PT_DISCO}, {LRS_KICK, 32, PT_LARSEN}, {PRP_LOW, 33, PT_PREPARED}, {SCR_DRUM, 34, PT_SCRAP}, {GAT_KICK, 35, PT_GATED}, {SWM_KICK, 36, PT_SWARM}, {S7_BD, 37, PT_707}};
constexpr const Run& runOf(int kind) {
	int at = 0;
	for (int i = 0; i < static_cast<int>(sizeof(kRuns) / sizeof(kRuns[0])); i++)
		if (kind >= kRuns[i].first)
			at = i;
	return kRuns[at];
}
constexpr int boxOf(int kind) { return runOf(kind).box; }
constexpr int partOf(int kind) { return runOf(kind).part; }
/// (lot 2512) The first voice GEN did not know before (GenSound.hpp, GenSettings::pool).
constexpr int kLot2512 = E12_CP;
constexpr int kLot2512c = TB_KICK;
constexpr int kLot2512d = WTR_KICK;
constexpr int kLot2612 = DSC_KICK;
constexpr int kLot2812 = S7_BD;

struct Pitch {
	float hz, semis;
};
#define BOITE_PITCH(id, court, son, hz, demi, niveau, noms, init, titre) {hz, demi},
#define BOITE_LEVEL(id, court, son, hz, demi, niveau, noms, init, titre) niveau,
#define BOITE_INIT(id, court, son, hz, demi, niveau, noms, init, titre) {BOITE_OUVRE init},
#define BOITE_NAME(id, court, son, hz, demi, niveau, noms, init, titre) court,
constexpr Pitch kPitch[kKinds] = {BOITES(BOITE_PITCH)};
constexpr float kInit[kKinds][10] = {BOITES(BOITE_INIT)};
constexpr const char* kName[kKinds] = {BOITES(BOITE_NAME)};
/// What brings each voice at its first values to the level of the voices of its family in
/// FORÊT (measured: tests/moteurs/foret_boites.cpp).
constexpr float kLevel[kKinds] = {
#include "Niveaux.inl"
};

/// The controls that are switches: the ER-1's TYPE and WAVE, the Perkons' MODE, BENT's ADDR and DATA, the PHONE's KEY and CALL, the CHORD of GT HIT and SW RISE. How many places control `i`
/// (0 TUNE .. 9) of voice `kind` has, 0 = a knob; and the word of a value.
constexpr int stepsOf(int kind, int i) { return kind == PK_FM && i == 3 ? 9 : kind == GAT_HIT ? (i == 4 ? 4 : 0) : kind == SWM_RISE ? (i == 5 ? 4 : 0) : kind == PHO_KEYS ? (i == 4 ? 16 : 0) : kind == PHO_TONE ? (i == 4 ? 4 : 0) : kind >= BN_BD && kind <= BN_CB ? (i == 4 ? 8 : i == 5 ? 6 : 0) : kind >= PK_FOLD && kind <= PK_RIDE ? (i == 4 ? 3 : 0) : kind >= ER_KICK && kind <= ER_RING ? (i == 4 ? 6 : i == 5 ? 2 : 0) : 0; }
inline int stepAt(int steps, float v) {
	int s = static_cast<int>(sat01(v) * static_cast<float>(steps));
	return s >= steps ? steps - 1 : s;
}
inline const char* stepWord(int kind, int i, float v) {
	static const char* const types[6] = {"SAW", "SQUARE", "TRI", "S&H", "NOISE", "ENV"};
	static const char* const waves[2] = {"SINE", "TRI"};
	static const char* const modes[PK_RIDE - PK_FOLD + 1][3] = {{"CLICK", "NOISE", "KNOCK"}, {"ANALOG", "FORMANT", "STAIRS"}, {"SINE", "SQUARE", "FEEDBK"}, {"WHITE", "CRACKLE", "RING"},
	                                                            {"STRING", "DRUM", "BAR"}, {"NOISE", "METAL", "DIGITAL"}, {"BRIGHT", "GLASS", "DARK"}};
	static const char* const addr[8] = {"WIRED", "A4 HIGH", "A6 LOW", "A3=A7", "A9xA12", "A2xA10", "A8=A5", "A12=BANK"};
	static const char* const data[6] = {"WIRED", "NO SIGN", "D14xD13", "D15xD9", "D12 LOW", "MIRROR"};
	static const char* const keys[16] = {"1", "2", "3", "A", "4", "5", "6", "B", "7", "8", "9", "C", "*", "0", "#", "D"};
	static const char* const calls[4] = {"DIAL", "RING", "BUSY", "ERROR"};
	static const char* const chords[2][4] = {{"OCTAVES", "FIFTH", "MINOR", "MAJOR"}, {"UNISON", "OCTAVES", "FIFTH", "MINOR"}};
	static const char* const ratios[9] = {"0.5", "1", "1.5", "2", "3", "4", "5", "7", "11"};
	int n = stepsOf(kind, i);
	if (n && kind == PK_FM && i == 3)
		return ratios[stepAt(n, v)];  // (relecture) RATIO (Perkons.hpp)
	if (n && kind >= kLot2612)
		return chords[kind == SWM_RISE][stepAt(n, v)];
	if (n && kind >= kLot2512d)
		return kind == PHO_KEYS ? keys[stepAt(n, v)] : calls[stepAt(n, v)];
	if (n && kind >= BN_BD)
		return i == 4 ? addr[stepAt(n, v)] : data[stepAt(n, v)];
	if (n && kind >= PK_FOLD)
		return modes[kind - PK_FOLD][stepAt(n, v)];
	return !n ? "" : i == 4 ? types[stepAt(n, v)] : waves[stepAt(n, v)];
}

struct Voice {
	int kind = DRM_KICK, part = PT_VERMONA;
	bool active = false;
	float vel = 1.f, sr = 48000.f, dt = 1.f / 48000.f;
	float p[10] = {};
	float pitch = 0.f, press = 0.f;
	float hz = 100.f;
	// What the boxes share out among their voices.
	float e[3] = {}, k[3] = {};  // envelopes and how they fall
	float ph[6] = {}, w[7] = {}, s[5] = {};
	Filt f[4];
	Tank tank[2], m[8];  // m, g: the modes of the modelled drums and how hard each is hit
	float g[8] = {};
	Rand rnd;
	float whiteK = 1.f;
	Register reg, chaos;
	int hits = 0, next = 0, pos = 0;  // pos: the sample the E12 reads
	long age = 0;  // samples since the hit
	float line[4096] = {};  // the string of PK PLUCK, the sheet of MESH (the first 2048); the loop of LARSEN
	float lit = 0.f, meshE = 0.f;  // VACTROL: the lamp; MESH: how far it is stretched
	int meshOf = -1, meshAt = 0;   // MESH: whose sheet `line` holds, which half is now
	bool again_ = false;           // the voice struck again while it rang
	int tick = 0;
	float was = 0.f, seam = 0.f, seamK = 0.f, quiet = 0.f, dc = 0.f;
	bool fresh = false;

	/// A hit. `c`: the ten controls. A voice struck again while it rings starts again as its
	/// circuit does; what the cut would jump by is let go over 1.5 ms (no click).
	void strike(int which, float velocity, const float* c, float octaves, float rate) {
		which = which < 0 || which >= kKinds ? 0 : which;
		bool again = active && which == kind;
		again_ = again;
		if (!again) {
			for (float& x : ph)
				x = 0.f;
			was = 0.f;
			for (float& x : s)
				x = 0.f;
		}
		kind = which;
		part = partOf(kind);
		if (part != PT_MESH || !again)
			meshOf = -1;
		vel = sat01(velocity);
		sr = rate;
		dt = 1.f / sr;
		whiteK = std::sqrt(sr / 48000.f);
		seamK = std::exp(-1.f / (0.0015f * sr));
		if (!again || kPitch[which].semis > 0.f)  // a noise struck again goes on in its filters: nothing is cut
			for (Filt& x : f)
				x.clear();
		if (!again || kPitch[which].semis > 0.f)
			for (Tank& x : m)
				x.clear();
		tank[0].clear();
		tank[1].clear();
		if (kind != DRM_CH && kind != DRM_OH && part != PT_DR110 && part != PT_KPR)  // the free-running squares go on
			for (float& x : ph)
				x = 0.f;
		set(c, octaves, 0.f);
		age = 0;
		tick = 0;
		hits = 0;
		quiet = 1.f;
		active = fresh = true;
		e[0] = e[1] = e[2] = 0.f;  // each start opens those its voice uses
		switch (part) {
			case PT_VERMONA: startVermona(); break;
			case PT_MINIPOPS: startMinipops(); break;
			case PT_ER1: startEr1(); break;
			case PT_DR110: startDr110(); break;
			case PT_PULSAR: startPulsar(); break;
			case PT_KPR: startKpr(); break;
			case PT_TAMA: startTama(); break;
			case PT_TRX: startTrx(); break;
			case PT_EFM: startEfm(); break;
			case PT_E12: startE12(); break;
			case PT_PI: startPi(); break;
			case PT_RYTM: startRytm(); break;
			case PT_NORD: startNord(); break;
			case PT_VOLCAK: startVolcaK(); break;
			case PT_VOLCAB: startVolcaB(); break;
			case PT_PLUS: startPlus(); break;
			case PT_XBASE: startXBase(); break;
			case PT_PERKONS: startPerkons(); break;
			case PT_PLUMB: startPlumb(); break;
			case PT_HARD: startHard(); break;
			case PT_TUBES: startTubes(); break;
			case PT_BENT: startBent(); break;
			case PT_MOUTH: startMouth(); break;
			case PT_VACTROL: startVactrol(); break;
			case PT_MESH: startMesh(); break;
			case PT_MOTORS: startMotors(); break;
			case PT_WATER: startWater(); break;
			case PT_GLASS: startGlass(); break;
			case PT_PAPER: startPaper(); break;
			case PT_WIRES: startWires(); break;
			case PT_PHONE: startPhone(); break;
			case PT_RADIO: startRadio(); break;
			case PT_FAUNA: startFauna(); break;
			case PT_PALMAS: startPalmas(); break;
			case PT_DISCO: startDisco(); break;
			case PT_LARSEN: startLarsen(); break;
			case PT_PREPARED: startPrepared(); break;
			case PT_SCRAP: startScrap(); break;
			case PT_GATED: startGated(); break;
			case PT_SWARM: startSwarm(); break;
			case PT_707: start707(); break;
			default: startDmx();
		}
	}
	/// The controls as they are now (every sample if the caller likes).
	void set(const float* c, float octaves, float pressure) {
		for (int i = 0; i < 10; i++)
			p[i] = sat01(c[i]);
		pitch = octaves;
		press = pressure;
	}
	float step() {
		if (!active)
			return 0.f;
		if (--tick <= 0) {
			tick = kTick;
			hz = kPitch[kind].hz * std::exp2((p[0] - 0.5f) * kPitch[kind].semis / 6.f + pitch);
			hz = hz > 0.4f * sr ? 0.4f * sr : hz;
			switch (part) {
				case PT_VERMONA: tickVermona(); break;
				case PT_MINIPOPS: tickMinipops(); break;
				case PT_ER1: tickEr1(); break;
				case PT_DR110: tickDr110(); break;
				case PT_PULSAR: tickPulsar(); break;
				case PT_KPR: tickKpr(); break;
				case PT_TAMA: tickTama(); break;
				case PT_TRX: tickTrx(); break;
				case PT_EFM: tickEfm(); break;
				case PT_E12: tickE12(); break;
				case PT_PI: tickPi(); break;
				case PT_RYTM: tickRytm(); break;
				case PT_NORD: tickNord(); break;
				case PT_VOLCAK: tickVolcaK(); break;
				case PT_VOLCAB: tickVolcaB(); break;
				case PT_PLUS: tickPlus(); break;
				case PT_XBASE: tickXBase(); break;
				case PT_PERKONS: tickPerkons(); break;
				case PT_PLUMB: tickPlumb(); break;
				case PT_HARD: tickHard(); break;
				case PT_TUBES: tickTubes(); break;
				case PT_BENT: tickBent(); break;
				case PT_MOUTH: tickMouth(); break;
				case PT_VACTROL: tickVactrol(); break;
				case PT_MESH: tickMesh(); break;
				case PT_MOTORS: tickMotors(); break;
				case PT_WATER: tickWater(); break;
				case PT_GLASS: tickGlass(); break;
				case PT_PAPER: tickPaper(); break;
				case PT_WIRES: tickWires(); break;
				case PT_PHONE: tickPhone(); break;
				case PT_RADIO: tickRadio(); break;
				case PT_FAUNA: tickFauna(); break;
				case PT_PALMAS: tickPalmas(); break;
				case PT_DISCO: tickDisco(); break;
				case PT_LARSEN: tickLarsen(); break;
				case PT_PREPARED: tickPrepared(); break;
				case PT_SCRAP: tickScrap(); break;
				case PT_GATED: tickGated(); break;
				case PT_SWARM: tickSwarm(); break;
				case PT_707: tick707(); break;
				default: tickDmx();
			}
			// Rest: the envelopes under -80 dB and nothing heard for a while.
			if (!fresh && hits <= 0 && e[0] < 1e-4f && e[1] < 1e-4f && e[2] < 1e-4f && quiet < 1e-4f) {
				active = false;
				was = 0.f;
				return 0.f;
			}
		}
		float y = 0.f;
		switch (part) {
			case PT_VERMONA: y = runVermona(); break;
			case PT_MINIPOPS: y = runMinipops(); break;
			case PT_ER1: y = runEr1(); break;
			case PT_DR110: y = runDr110(); break;
			case PT_PULSAR: y = runPulsar(); break;
			case PT_KPR: y = runKpr(); break;
			case PT_TAMA: y = runTama(); break;
			case PT_TRX: y = runTrx(); break;
			case PT_EFM: y = runEfm(); break;
			case PT_E12: y = runE12(); break;
			case PT_PI: y = runPi(); break;
			case PT_RYTM: y = runRytm(); break;
			case PT_NORD: y = runNord(); break;
			case PT_VOLCAK: y = runVolcaK(); break;
			case PT_VOLCAB: y = runVolcaB(); break;
			case PT_PLUS: y = runPlus(); break;
			case PT_XBASE: y = runXBase(); break;
			case PT_PERKONS: y = runPerkons(); break;
			case PT_PLUMB: y = runPlumb(); break;
			case PT_HARD: y = runHard(); break;
			case PT_TUBES: y = runTubes(); break;
			case PT_BENT: y = runBent(); break;
			case PT_MOUTH: y = runMouth(); break;
			case PT_VACTROL: y = runVactrol(); break;
			case PT_MESH: y = runMesh(); break;
			case PT_MOTORS: y = runMotors(); break;
			case PT_WATER: y = runWater(); break;
			case PT_GLASS: y = runGlass(); break;
			case PT_PAPER: y = runPaper(); break;
			case PT_WIRES: y = runWires(); break;
			case PT_PHONE: y = runPhone(); break;
			case PT_RADIO: y = runRadio(); break;
			case PT_FAUNA: y = runFauna(); break;
			case PT_PALMAS: y = runPalmas(); break;
			case PT_DISCO: y = runDisco(); break;
			case PT_LARSEN: y = runLarsen(); break;
			case PT_PREPARED: y = runPrepared(); break;
			case PT_SCRAP: y = runScrap(); break;
			case PT_GATED: y = runGated(); break;
			case PT_SWARM: y = runSwarm(); break;
			case PT_707: y = run707(); break;
			default: y = runDmx();
		}
		age++;
		float a = std::fabs(y);
		if (a > 1.f)  // a resonance pushed to its end stays under 1.8
			y = (y > 0.f ? 1.f : -1.f) * (1.f + 0.8f * tanhF((a - 1.f) / 0.8f));
		y *= kLevel[kind];
		// (lot 25) What was measured on 502 voices: a constant of 10 to 23 % of the crest under three of them
		// (their curve is not even: it leaves by 15 Hz), a crest of 11 and 12.5 V where the others hold 8.
		if (kind == VK_KICK || kind == VK_BASS || kind == PHO_TONE) {
			dc = fresh && !again_ ? 0.f : dc + 94.25f * dt * (y - dc);
			y -= dc;
		}
		else if (kind == WTR_DROP || kind == PRP_LOW) {
			a = std::fabs(y);
			if (a > 1.2f)
				y = (y > 0.f ? 1.f : -1.f) * (1.2f + 0.6f * tanhF((a - 1.2f) / 0.6f));
		}
		if (fresh) {
			fresh = false;
			seam = (kPitch[kind].semis > 0.f || kind == AR_HLAB || kind >= kLot2512d) && was != 0.f ? was - y : 0.f;  // a noise has no wave to cut; HH LAB is six squares, low ones too; the boxes of matter ring under their noise
		}
		if (seam != 0.f) {
			y += seam;
			seam = std::fabs(seam) > 1e-6f ? seam * seamK : 0.f;
		}
		if (part >= PT_TRX) {  // a let-go cut can add to a peak: the same end
			const float top = 1.8f * kLevel[kind];
			y = y > top ? top : (y < -top ? -top : y);
		}
		was = y;
		a = std::fabs(y);
		quiet = a > quiet ? a : quiet * (1.f - 60.f * dt);
		return y;
	}

private:
	/// A white noise as loud in a filter's band at any sample rate.
	float white() { return whiteK * rnd.next(); }
	/// The factor of an envelope that falls 60 dB in `t60` seconds.
	float fall(float t60) const { return std::exp(-6.9077553f * dt / t60); }
	/// TUNE's travel for a voice with no pitch of its own: +-`semis` round its middle.
	float tuneBy(float semis) const { return std::exp2((p[0] - 0.5f) * semis / 6.f + pitch); }
	/// Control `i`, the same up to `from` (where the kits have it), `by` times faster beyond: a travel heard to its end.
	float past(int i, float from, float by) const { return p[i] > from ? from + by * (p[i] - from) : p[i]; }
	void turn(int i, float hertz) {
		float d = hertz * dt;
		d = d > 0.45f ? 0.45f : (d < -0.45f ? -0.45f : d);
		ph[i] += d;
		ph[i] -= std::floor(ph[i]);
	}
	/// The peak that strikes: half a sine of `seconds` at the hit.
	float peak(float seconds) const {
		float t = age * dt / seconds;
		return t < 1.f ? sine(0.5f * t) : 0.f;
	}
	// (lot 2512d) What the boxes of matter share: partials struck one by one, events in time, a place round the sound.
	float u01() { return 0.5f + 0.5f * rnd.next(); }
	int secs(float s) const { return 1 + static_cast<int>(s * sr); }
	/// The next event is now (`next` samples were left; 0 = none is waiting).
	bool due() { return next > 0 && --next <= 0; }
	/// Partial `i` rings at `hertz` for `t60`, struck by `x` on top of what it still has.
	void ring(int i, float hertz, float t60, float x) {
		m[i].tune(hertz, t60, sr);
		if (m[i].s != 0.f)
			m[i].re += x;
	}
	float rings() {
		float y = 0.f;
		for (Tank& q : m)
			y += q.run(0.f);
		return y;
	}
	/// Three early echoes, under 20 ms, that come back (`line`, silent at the start of a new voice: hush()).
	float halo(float x, float amount) {
		auto tap = [&](float s) {
			const int back = static_cast<int>(s * sr);
			return line[(meshAt - (back > 2047 ? 2047 : back)) & 2047];
		};
		const float near1 = tap(0.0071f), wall = tap(0.0127f), far1 = tap(0.0193f);
		const float y = x + amount * (0.8f * near1 - 0.7f * wall + 0.7f * far1);
		line[meshAt & 2047] = x + amount * (0.48f * far1 - 0.36f * wall);  // and the walls answer each other
		meshAt = (meshAt + 1) & 2047;
		return y;
	}
	void hush() {
		if (!again_)
			for (float& x : line)
				x = 0.f;
	}
	// (lot 2612) A filter whose corner moves at every sample: a sweep with no steps. `damp` = 1 / Q.
	void glide(Filt& q, float hertz, float damp) const {
		float x = 0.5f * kTau * hertz * dt;
		x = x > 1.25f ? 1.25f : x;
		const float x2 = x * x;
		q.g = x * (15.f - x2) / (15.f - 6.f * x2);
		q.k = damp;
		q.h = 1.f / (1.f + q.g * (q.g + damp));
	}
	/// `line` as it was `back` samples ago, between the samples too (four points); put() writes the sample that is now.
	float tap(float back) const {
		back = back < 2.f ? 2.f : (back > 4092.f ? 4092.f : back);
		const int i = static_cast<int>(back);
		const float t = back - static_cast<float>(i);
		const float a = line[(meshAt - i + 1) & 4095], b = line[(meshAt - i) & 4095], c = line[(meshAt - i - 1) & 4095], d = line[(meshAt - i - 2) & 4095];
		return b + 0.5f * t * (c - a + t * (2.f * a - 5.f * b + 4.f * c - d + t * (3.f * (b - c) + d - a)));
	}
	void put(float x) {
		line[meshAt & 4095] = x;
		meshAt = (meshAt + 1) & 4095;
	}
#define BOITES_CORPS
#undef BOITE_ER1_L
#undef BOITE_ND_L
#include "Vermona.hpp"
#include "MiniPops.hpp"
#include "Er1.hpp"
#include "Dr110.hpp"
#include "Pulsar23.hpp"
#include "Kpr77.hpp"
#include "Techstar.hpp"
#include "MdTrx.hpp"
#include "MdEfm.hpp"
#include "MdE12.hpp"
#include "MdPi.hpp"
#include "Rytm.hpp"
#include "Nord.hpp"
#include "VolcaKick.hpp"
#include "VolcaBeats.hpp"
#include "Plus.hpp"
#include "XBase.hpp"
#include "Perkons.hpp"
#include "Plumbutter.hpp"
#include "Hard.hpp"
#include "Dmx.hpp"
#include "Tubes.hpp"
#include "Bent.hpp"
#include "Mouth.hpp"
#include "Vactrol.hpp"
#include "Mesh.hpp"
#include "Motors.hpp"
#include "Water.hpp"
#include "Glass.hpp"
#include "Paper.hpp"
#include "Wires.hpp"
#include "Phone.hpp"
#include "Radio.hpp"
#include "Fauna.hpp"
#include "Palmas.hpp"
#include "Disco.hpp"
#include "Larsen.hpp"
#include "Prepared.hpp"
#include "Scrap.hpp"
#include "Gated.hpp"
#include "Swarm.hpp"
#include "Tr707.hpp"
#undef BOITES_CORPS
};

}  // namespace boites
}  // namespace foret
