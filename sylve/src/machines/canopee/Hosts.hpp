#pragma once
// CANOPÉE — the engines it hosts, unchanged.
//
// CANOPÉE makes no sound of its own: each layer plays the Push surface of one
// of the polysynth replicas (machines/<name>/Push<X>.hpp), the very object its
// own instrument plays, with the replica's engine inside it. Nothing of those
// folders is edited. A Host below is what the Rack module of that instrument
// does around its surface (src/instruments/<X>.cpp, processAudio and the
// params), without Rack: the panel's passes at the same rate, the jacks
// unplugged, the audio handed over as that module hands it to Push Core. So
// for the same notes and the same params a Host gives the samples the
// instrument gives (tests/test_canopee.cpp holds it to that, engine by
// engine).
//
// The params. The surface's `knob` array is the store, as the Rack params are
// for the instrument: an id here is the id of the Rack param of that module
// (the same ids its Device pages are written with), so a page, a preset file
// and the common page all speak of the same thing. The few params of a module
// that are not in `knob` (the Juno's rear panel, the buttons of the digital
// panels) live in `extra`. Their ranges are copied from the module's
// configParam calls, through the replica's own tables where it has them.
//
// Pure C++17, no Rack header. Nothing is allocated after construction: the
// surfaces are built once, in the constructor (UI thread).
#include "../../core/GrownSwitch.hpp"
#include "../juno106/PushJuno.hpp"
#include "../prophet5/PushProphet5.hpp"
#include "../jupiter8/PushJupiter8.hpp"
#include "../ppgwave/PushWave.hpp"
#include "../dx7/PushDX7.hpp"
#include "../polysix/PushPolysix.hpp"
#include "../solina/PushSolina.hpp"
#include "../virus/PushVirus.hpp"
#include "../jp8000/PushJP8000.hpp"
#include "../cz101/PushCZ101.hpp"
#include "../ps3100/PushPS3100.hpp"
#include "../monopoly/PushMonoPoly.hpp"
#include "../nordlead/PushNordLead.hpp"

#include "Json.hpp"  // (corr2 onde) Host::writeKeys / readKeys
#include "VoiceMod.hpp"  // (parnote) the modulation of a voice
#include "AddedEnv.hpp"  // (lot 19) the volume envelope an engine lacks

#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace voix {
struct Mine;  // (lot 21) Lyrics.hpp: the phrases written by hand
}
namespace canopee {

using machine::Context;

// --- the engines ---------------------------------------------------------------
enum Engine : int {
	E_JUNO,
	E_PROPHET5,
	E_JUPITER8,
	E_PPG,
	E_DX7,
	E_POLYSIX,
	E_SOLINA,
	E_VIRUS,
	E_JP8000,
	E_CZ101,
	E_PS3100,
	E_MONOPOLY,
	E_NORDLEAD,
	// (2026-11-17, lot SONS2) CANOPEE's own keyboards (KeysHosts.hpp), after the replicas.
	E_TINE,
	E_REED,
	E_ORGAN,
	E_CHOIR,  // (SONS2 voix) machines/canopee/Choir.hpp
	// (2026-11-17, lot SONS3) CANOPEE's own synthesizers (SynthsHosts.hpp), after the replicas.
	E_CHIP,
	E_HOOVER,
	E_BOWED,  // (SONS3 acoustique) AcousticHosts.hpp
	E_WINDS,
	E_PIANO,   // (SONS4 cordes) CordesHosts.hpp
	E_PLUCK,
	E_MALLET,
	E_DRONES,  // (2026-11-19, réanalyse 3) Drones.hpp: free reeds, pipes, voice drones
	// (2026-11-23, lot v2 moteurs) four polysynths of the house (OwnPoly.hpp); their
	// native locks take a third range of ids (Canopee::nativeLock).
	E_VECTOR,    // Vector.hpp: four sources on a cross (Prophet VS, Wavestation)
	E_ADDITIVE,  // AddPoly.hpp: BRUME's partials played in chords (Kawai K5)
	E_POLYSEM,   // PolySem.hpp: eight SEMs (Oberheim Four / Eight Voice)
	E_CS80,      // Cs80.hpp: two layers a voice, HPF + LPF, touch (Yamaha CS-80)
	// (v3 POLLEN / SOURCE, 2026-11-23) the engines of the two machines made of
	// CANOPEE (instruments/Canopee.cpp, struct Pollen and struct Source), in
	// CANOPEE's list too; native locks in the third range (E_COUNT <= 34).
	E_GRAINS,    // Pollen.hpp: POLLEN's granular cloud (GR-1, the Arbhar's laws), eats a machine
	E_VOCODER,   // SourceHosts.hpp: the VP-330, its carrier another machine or its own
	E_SPEAK,     // SourceHosts.hpp + Voix.hpp: the talking voice (Speak & Spell)
	E_HARMO,     // SourceHosts.hpp: the harmonizer, the voice to every key
	// (lot 0312, nappes) the last place (E_COUNT == 34: the third range of locks is full).
	E_TERRAIN,   // Terrain.hpp: wave terrain synthesis, a surface read along an orbit
	// (lot 1412) the last place: native locks in a fourth range (E_COUNT <= 38).
	E_ONDE,      // OndeHost.hpp + machines/onde: a wavetable synth, its matrix of 16 links
	// (2026-12-24, lot 2412 moteurs)
	E_TX81Z,     // Tx81zPoly.hpp: four operators, eight waves
	E_FARFISA,   // Farfisa.hpp: the transistor organ, twelve oscillators divided
	// (2026-12-25) the last place of the fourth range (E_COUNT <= 38): six instruments by MODEL.
	E_RARE,      // Rarities.hpp: FS1R, Synthex, Novachord, Ondioline, VL-1, SK-1
	// (lot 2412 moteurs 3) from the 39th engine on, native locks in a fifth range (E_COUNT <= 41).
	E_SCANNED,   // ScannedPoly.hpp: a slow string read as a wave
	// (2026-12-25, moteurs 4) five instruments by MODEL.
	E_EIGHTY,    // Eighties.hpp: D-50, M1, SY99, Memorymoog, Wavestation
	// (2026-12-25, moteurs 5) the last place of the fifth range (E_COUNT == 41): eight by MODEL.
	E_DIGITAL,   // Digital.hpp: YM2612, Paula, POKEY, YM2149, wave RAMs, the 1-bit beeper, GENDYN, VAST
	E_COUNT
};

/// What CANOPÉE shows of an engine. `hue` is its colour on the pads, `rgb` its
/// accent on the VCV panel, `font` the style its name is drawn in there (in the
/// spirit of the brand, no logo).
enum NameStyle : uint8_t { STYLE_ROLAND, STYLE_SEQUENTIAL, STYLE_PPG, STYLE_YAMAHA, STYLE_KORG, STYLE_ARP, STYLE_ACCESS, STYLE_CASIO, STYLE_CLAVIA };
struct EngineInfo {
	const char* name;   // on the panel
	const char* label;  // on the display: 8 characters at most
	const char* tag;    // 4 characters
	const char* slug;   // the Rack model of its own instrument (preset files)
	push::PushColor hue;
	uint32_t rgb;
	uint8_t style;
	int voices;         // its polyphony, as its instrument has it
};

constexpr EngineInfo kEngines[E_COUNT] = {
	{"Juno-106", "Juno-106", "JUNO", "Juno", push::PushColor::Magenta, 0xE0457Bu, STYLE_ROLAND, 6},
	{"Prophet-5", "Prophet5", "P5", "Prophet5", push::PushColor::Lime, 0xC9A45Cu, STYLE_SEQUENTIAL, 5},
	{"Jupiter-8", "Jupiter8", "JP8", "Jupiter8", push::PushColor::Sky, 0x3FA9E0u, STYLE_ROLAND, 8},
	{"PPG Wave 2.2", "PPG Wave", "PPG", "Wave22", push::PushColor::Ocean, 0x2F6FD0u, STYLE_PPG, 8},
	{"DX7", "DX7", "DX7", "DX7", push::PushColor::Green, 0x4CC38Au, STYLE_YAMAHA, 16},
	{"Polysix", "Polysix", "PSIX", "Polysix", push::PushColor::Blue, 0xE8833Au, STYLE_KORG, 6},
	{"Solina", "Solina", "SOL", "Solina", push::PushColor::Amber, 0xF0B43Cu, STYLE_ARP, 49},
	{"Virus B", "Virus B", "VIR", "Virus", push::PushColor::Spring, 0xD8312Fu, STYLE_ACCESS, 12},
	{"JP-8000", "JP-8000", "JP8K", "JP8000", push::PushColor::Cyan, 0x7FB8D8u, STYLE_ROLAND, 8},
	{"CZ-101", "CZ-101", "CZ", "CZ101", push::PushColor::Yellow, 0xD9C24Au, STYLE_CASIO, 8},
	{"PS-3100", "PS-3100", "PS31", "PS3100", push::PushColor::Pink, 0xE07AA8u, STYLE_KORG, 48},
	{"Mono/Poly", "MonoPoly", "M/P", "MonoPoly", push::PushColor::Orange, 0xF07A2Au, STYLE_KORG, 4},
	{"Nord Lead 2", "NordLd 2", "NL2", "NordLead", push::PushColor::Red, 0xE02B2Bu, STYLE_CLAVIA, 16},
	// (2026-11-17, lot SONS2) No instrument of their own: the slug names their sounds.
	{"Tine EP", "Tine EP", "TINE", "CanopeeTine", push::PushColor::Turquoise, 0x46C8B4u, STYLE_SEQUENTIAL, 16},
	{"Wurlitzer EP", "Wurli EP", "WURL", "CanopeeReed", push::PushColor::Orchid, 0xC07AD8u, STYLE_SEQUENTIAL, 16},
	{"Tonewheel Organ", "Organ", "ORG", "CanopeeOrgan", push::PushColor::Purple, 0xB0503Cu, STYLE_SEQUENTIAL, 61},
	{"Choir", "Choir", "CHOR", "CanopeeChoir", push::PushColor::OrchidLight, 0xB98CE0u, STYLE_ROLAND, 8},  // (SONS2 voix; fusion: Orchid is the Reed EP's)
	// (2026-11-17, lot SONS3) No instrument of their own: the slug names their sounds.
	{"Chiptune", "Chiptune", "CHIP", "CanopeeChip", push::PushColor::LimeLight, 0x7CD84Au, STYLE_CASIO, 8},
	{"Hoover", "Hoover", "HOOV", "CanopeeHoover", push::PushColor::MagentaLight, 0xC03CD8u, STYLE_ROLAND, 6},
	{"Bowed Strings", "Bowed", "BOW", "CanopeeBowed", push::PushColor::AmberDim, 0xB8743Cu, STYLE_ROLAND, 8},  // (SONS3)
	{"Winds", "Winds", "WIND", "CanopeeWinds", push::PushColor::YellowDim, 0xC8B060u, STYLE_ROLAND, 8},       // (SONS3)
	{"Piano", "Piano", "PNO", "CanopeePiano", push::PushColor::White, 0xE8E2D0u, STYLE_ROLAND, 16},             // (SONS4)
	{"Plucked Strings", "Pluck", "PLK", "CanopeePluck", push::PushColor::AmberLight, 0xD8A060u, STYLE_ROLAND, 12},  // (SONS4)
	{"Mallets", "Mallet", "MLT", "CanopeeMallet", push::PushColor::SpringLight, 0x8CD8A8u, STYLE_ROLAND, 16},     // (SONS4)
	{"Reeds and Drones", "Drones", "DRN", "CanopeeDrones", push::PushColor::RedLight, 0xD89048u, STYLE_ROLAND, 8},  // (réanalyse 3)
	// (2026-11-23, lot v2 moteurs)
	{"Vector", "Vector", "VEC", "CanopeeVector", push::PushColor::OceanLight, 0x58A8E8u, STYLE_SEQUENTIAL, 8},
	{"Additive", "Additive", "ADD", "CanopeeAdditive", push::PushColor::CyanLight, 0x68D0E0u, STYLE_KORG, 8},
	{"Poly SEM", "Poly SEM", "PSEM", "CanopeePolySem", push::PushColor::GreenLight, 0x9CD870u, STYLE_ARP, 8},
	{"CS-80", "CS-80", "CS80", "CanopeeCs80", push::PushColor::PinkLight, 0xE8707Cu, STYLE_YAMAHA, 8},
	// (v3 POLLEN / SOURCE)
	{"Grains", "Grains", "GRN", "CanopeeGrains", push::PushColor::YellowLight, 0xE8D25Au, STYLE_KORG, 8},
	{"VP-330 Vocoder", "VP-330", "VP33", "CanopeeVocoder", push::PushColor::SkyLight, 0x7AB8E8u, STYLE_ROLAND, 8},
	{"Speak", "Speak", "SPK", "CanopeeSpeak", push::PushColor::OrchidDim, 0xE85A4Au, STYLE_CASIO, 4},
	{"Harmonizer", "Harmo", "HRM", "CanopeeHarmo", push::PushColor::BlueLight, 0x5A7AE8u, STYLE_SEQUENTIAL, 6},
	{"Wave Terrain", "Terrain", "TERR", "CanopeeTerrain", push::PushColor::TurquoiseLight, 0x5AD8B8u, STYLE_KORG, 8},  // (lot 0312)
	{"Onde", "Onde", "ONDE", "CanopeeOnde", push::PushColor::CyanDim, 0x4AB0C8u, STYLE_ACCESS, 8},  // (lot 1412)
	{"TX81Z", "TX81Z", "TX81", "CanopeeTx81z", push::PushColor::GreenDim, 0x5FB08Cu, STYLE_YAMAHA, 8},  // (lot 2412 moteurs)
	{"Farfisa Compact", "Farfisa", "FARF", "CanopeeFarfisa", push::PushColor::RedDim, 0xD04838u, STYLE_CASIO, 24},
	{"Rarities", "Rarities", "RARE", "CanopeeRare", push::PushColor::LimeDim, 0x9CB84Cu, STYLE_ARP, 8},  // (2026-12-25)
	{"Scanned String", "Scanned", "SCAN", "CanopeeScanned", push::PushColor::SkyDim, 0xA8C850u, STYLE_KORG, 8},  // (lot 2412 moteurs 3)
	{"Eighties", "Eighties", "80S", "CanopeeEighty", push::PushColor::CyanDim, 0x48A8C0u, STYLE_ARP, 8},  // (2026-12-25, moteurs 4)
	{"Digital", "Digital", "DIGI", "CanopeeDigital", push::PushColor::LimeLight, 0x68E070u, STYLE_CASIO, 8},  // (2026-12-25, moteurs 5)
};
#include "Instruments.inl"
/// (v3 POLLEN / SOURCE) The first engine of POLLEN and SOURCE: CANOPEE's own GEN
/// with ENGINES = ALL draws among those before it (its numbers as before).
constexpr int kFirstVoxEngine = E_GRAINS;
/// (fusion) An engine that is a replica's instrument (its own module exists,
/// the tests compare with it), not one of CANOPEE's own (keyboards, CHOIR,
/// synthesizers, acoustic, strings...): the first of those bounds them all.
constexpr bool replicaEngine(int e) { return e >= 0 && e < E_TINE; }

constexpr int kMaxParams = 320;  // the most params a hosted module has (DX7: 215 + its buttons)

enum ParamFlag : uint8_t {
	PF_SOUND = 1,    // a setting: saved, morphed, exported (not a key, a wheel that springs back)
	PF_STEPPED = 2,  // whole positions
};

// --- (lot 19) the volume envelope CANOPEE adds (AddedEnv.hpp) ------------------------------
/// Its four settings: the same ids on every engine that gets some, after all of the engine's own
/// params (there are fewer than kEnvId of them). A sound of before does not name them: at rest.
constexpr int kEnvId = 40, kEnvCount = 4, kEnvEnd = kEnvId + kEnvCount;
enum EnvSetting { ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
/// What each engine lacks, and so gets (a bit a setting); 0 = it has its own envelope.
constexpr uint8_t envAdded(int e) {
	constexpr int A = 1 << ENV_ATTACK, D = 1 << ENV_DECAY, S = 1 << ENV_SUSTAIN, R = 1 << ENV_RELEASE;
	return static_cast<uint8_t>(e == E_TINE || e == E_REED || e == E_PIANO || e == E_PLUCK || e == E_MALLET ? A | S  // struck, plucked
	                            : e == E_ORGAN                                                                 ? A | S | R  // contacts; Decay = the percussion's
	                            : e == E_DRONES || e == E_SOLINA || e == E_SPEAK                               ? D | S  // they hold
	                            : e == E_WINDS                                                                 ? D      // Sustain = the breath
	                            : e == E_FARFISA                                                               ? S      // Decay = the percussion's
	                            : e == E_BOWED                                                                 ? S      // (29/12) Decay = RING, the pizz's
	                                                                                                           : 0);
}
/// Where it does nothing: no Attack, Sustain at its top, no Release. Decay waits in its middle for
/// a Sustain lower than that; the WINDS', which has the breath for a Sustain, at 0.
constexpr float envRest(int e, int k) { return k == ENV_SUSTAIN ? 1.f : (k == ENV_DECAY && e != E_WINDS ? 0.5f : 0.f); }

/// Pressure as a Host receives it: per MIDI note (what the layer sends), and
/// the hardest of them (channel pressure, or the fallback).
struct Pressure {
	float note[128] = {};
	float most = 0.f;
};

/// What a hosted engine holds that is no param (its instrument saves it in its
/// patch, apart from the params): the owner's wavetable of the PPG, the chord
/// memories of the Polysix and the Mono/Poly, what the pressure presses on the
/// Jupiter-8, the JP-8000 and the Nord Lead 2, the wheels and levers that are
/// no params, the thirty-two memories of the CZ-101. Plain data: a layer keeps
/// one for all its engines (Canopee::Extras), saved with the patch and in the
/// user bank (canopee::extrasToJson), applied on the audio thread.
struct HostExtras {
	// PPG Wave 2.2: WAVETABLE 16, the owner's file.
	bool ppgLoaded = false, ppgHasUpper = false;
	wave22::Table ppgLower, ppgUpper;
	// Polysix: the assigner (POLY / CHORD MEMORY / UNISON, HOLD, ARP) and the chord.
	int p6Mode = 0, p6ChordSize = 1;
	bool p6Hold = false, p6Arp = false;
	float p6Chord[6] = {};
	// Mono/Poly: the chord of the four VCOs.
	bool mpOn[4] = {true, true, true, true};
	float mpOffset[4] = {};
	// What the pressure presses (Shift + lower 3 on their instruments), the arpeggio kept.
	bool jp8Pressure = false, jp8kPressure = false, nlPressure = false;
	int jp8ArpKept = 1;
	// The wheels and levers that are no params (Shift + strip on their instruments).
	float virusWheel = 0.f, jp8kLever = 0.f, czVibrato = 1.f, solinaPedal = 1.f;
	float junoLever = 0.f, jp8Pad = 0.f;
	// CZ-101: its 32 memories (16 internal, 16 of the cartridge), as its bytes.
	bool czMemory = false;  // false: as the instrument opens (not written)
	uint8_t czBytes[32][128] = {};
	HostExtras() {
		std::memset(ppgLower, 128, sizeof(ppgLower));
		std::memset(ppgUpper, 128, sizeof(ppgUpper));
	}
};

/// The part of it an engine's own button changes in play (the row above the pads): each entry of Undo has one a layer.
struct HostPlay {
	int p6Mode = 0, p6ChordSize = 1;
	bool p6Hold = false, p6Arp = false;
	float p6Chord[6] = {};
	bool mpOn[4] = {true, true, true, true};
	float mpOffset[4] = {};
	bool jp8Pressure = false, jp8kPressure = false, nlPressure = false;
};

/// One hosted engine: its instrument's surface and what its module does
/// around it.
struct Host {
	int engine = 0;
	int count = 0;                // the module's params
	int knobCount = 0;            // those in the surface's `knob`
	float* knob = nullptr;
	float extra[kMaxParams] = {};  // ids from knobCount up
	float lo[kMaxParams] = {}, hi[kMaxParams] = {};
	uint8_t flags[kMaxParams] = {};
	float sampleRate = 0.f;
	int divider = 0;              // samples since the module's last panel pass

	virtual ~Host() = default;

	// --- params --------------------------------------------------------------------
	float get(int id) const {
		if (id < 0 || id >= count)
			return 0.f;
		return id < knobCount ? knob[id] : extra[id];
	}
	void set(int id, float v) {
		if (id < 0 || id >= count)
			return;
		v = v < lo[id] ? lo[id] : (v > hi[id] ? hi[id] : v);
		if (flags[id] & PF_STEPPED)
			v = std::round(v);
		if (id < knobCount)
			knob[id] = v;
		else
			extra[id] = v;
	}
	/// (lot2012 onde) A hand turning param `id` from `from` to `to` (a Device page):
	/// the value to set (ONDE: ANALOG's Pos stops on its classic shapes).
	virtual float turned(int id, float from, float to) {
		(void) id;
		(void) from;
		return to;
	}
	bool sound(int id) const { return id >= 0 && id < count && (flags[id] & PF_SOUND); }
	bool stepped(int id) const { return id >= 0 && id < count && (flags[id] & PF_STEPPED); }
	/// 0..1 over the range, and back.
	float norm(int id) const {
		float a = lo[id], b = hi[id];
		return b > a ? (get(id) - a) / (b - a) : 0.f;
	}
	/// (moteurs 5) How many entries MODEL had when the first patches were saved (0: its list never grew).
	virtual int modelsBefore() const { return 0; }
	/// (lot 21) The same for any list that grew at its end (SPEAK's Phrase, Mode and Word).
	virtual int stepsBefore(int id) const { return id == modelParam() ? modelsBefore() : 0; }
	bool grown(int id) const { return stepsBefore(id) > 0; }
	/// The value a step's lock 0..1 stands for, and back: as norm(), but a MODEL whose list grew keeps
	/// the places of the entries of before; the others stand between them (core/GrownSwitch.hpp).
	float lockValue(int id, float x) const {
		if (grown(id))
			return lo[id] + static_cast<float>(core::grownIndex(x, stepsBefore(id), static_cast<int>(hi[id] - lo[id] + 1.5f)));
		return lo[id] + (hi[id] - lo[id]) * x;
	}
	float lockNorm(int id, float value) const {
		if (grown(id))
			return core::grownNorm(static_cast<int>(std::lround(value - lo[id])), stepsBefore(id));
		const float a = lo[id], b = hi[id];
		return b > a ? (value - a) / (b - a) : 0.f;
	}
	void setNorm(int id, float x) { set(id, lo[id] + (hi[id] - lo[id]) * (x < 0.f ? 0.f : (x > 1.f ? 1.f : x))); }
	void range(int id, float a, float b, uint8_t f) {
		lo[id] = a;
		hi[id] = b;
		flags[id] = f;
	}
	void copyTo(float* v) const {
		for (int i = 0; i < count; i++)
			v[i] = get(i);
	}
	void copyFrom(const float* v) {
		for (int i = 0; i < count; i++)
			if (sound(i))
				set(i, v[i]);
	}

	// --- the instrument's own pages -------------------------------------------------
	/// The Device pages of its instrument, after its first page.
	virtual const core::DeviceMap& pages() const = 0;
	/// (2026-12-25) Every page it can show, for the modulation and the names of the lanes:
	/// those of pages() but where a page follows a param (RARITIES: its MODEL). livePage():
	/// where page `pg` (1..) of allPages() stands in pages().
	virtual const core::DeviceMap& allPages() const { return pages(); }
	virtual int livePage(int pg) const { return pg; }
	/// (lot 7) How many different maps pages() can give (the JP-8000: one per pair of waves),
	/// and each of them.
	virtual int pageMaps() const { return 1; }
	virtual const core::DeviceMap& pageMap(int i) const {
		(void) i;
		return pages();
	}
	/// (lot 7) The pages as CANOPEE shows them: those of pages(), every envelope of the engine
	/// brought behind AMPLI (EnvPages.hpp). Made once with the host (makeHost), then only read.
	struct PageSet {
		const core::DevicePage* own = nullptr;  // the map it was made from
		std::vector<core::DevicePage> page;
		core::DeviceMap map;
	};
	std::vector<PageSet> pageSets;
	const core::DeviceMap& shownPages() const {
		const core::DeviceMap& own = pages();
		for (const PageSet& s : pageSets)
			if (s.own == own.pages)
				return s.map;
		return own;
	}
	/// (lot 7) THE VIEW: which operator (DX7), which envelope of which line (CZ-101) those pages
	/// show. A param of the host that is no setting of the sound: it changes nothing one hears,
	/// takes no lock, no route, no lane, and no patch keeps it. -1 = none.
	virtual int viewParam() const { return -1; }
	/// The control `id` this host adds to the instrument's own (the view; the sustain step of the
	/// envelope it shows). False: none of that name.
	virtual bool viewControl(int id, core::DeviceControl& dc) const {
		(void) id;
		(void) dc;
		return false;
	}
	/// True: control `id` of the instrument's pages is under one of viewControl()'s.
	virtual bool viewCovers(int id) const {
		(void) id;
		return false;
	}
	/// The name of page `pg` (1..) of shownPages(), what the view chose in it ("OP3 RATES").
	virtual void pageTitle(int pg, char* buf, size_t size) const {
		const core::DevicePage* p = shownPages().at(pg);
		std::snprintf(buf, size, "%s", p ? p->name : "");
	}
	/// (lot 7) The next move of its params is heard on the notes held too, for an engine that
	/// would wait for the next note or the next step of an envelope (CZ-101).
	virtual void heldFollow() {}
	/// What to say when the view was turned ("DCA 2: line 2 is silent"), "" = nothing.
	virtual void viewHint(char* buf, size_t size) const {
		if (size)
			buf[0] = 0;
	}
	/// What a control of those pages is right now (the operator, the line, the
	/// envelope the instrument has chosen), as its module's pageParam().
	virtual int pageParam(int id) const { return id; }
	/// The param encoder 0..7 turns on its first page, -1 = none (its module's
	/// autoTarget()).
	virtual int firstParam(int encoder) const = 0;
	/// An event for the surface itself: the encoders of its first page, its
	/// row above the pads, the strip (the bender, as on its instrument).
	virtual void event(const push::PushEvent& e, const Context& c) = 0;
	/// What its instrument draws: CANOPÉE takes the encoders' two lines and the
	/// lights of the row above the pads.
	virtual void render(core::Canvas& cv, const Context& c) const = 0;
	virtual void legend(core::Legend& l, bool shift, const Context& c) const = 0;

	// --- notes ---------------------------------------------------------------------
	/// `velocity`: the pad's, 1-127, converted as the instrument converts it.
	virtual void noteOn(int note, int velocity) = 0;
	virtual void noteOff(int note) = 0;
	/// Every note this host was given, let go (an engine change, a layer off).
	virtual void releaseNotes() = 0;
	/// What the engine's own HOLD keeps after its keys came up, let go too (after releaseNotes(): ALL OFF,
	/// another engine). The button stays as it is.
	virtual void dropHeld() {}
	virtual int gated() const = 0;

	// --- time ----------------------------------------------------------------------
	virtual void setSampleRate(float sr) = 0;
	virtual void tick(int64_t t, const Context& c) {
		(void) t;
		(void) c;
	}
	virtual void transportReset() {}
	/// One sample, as its module's processAudio() with no cable: (l, r) is what
	/// that module hands to Push Core.
	virtual void process(const Context& c, const Pressure& p, float& l, float& r) = 0;

	// --- sounds --------------------------------------------------------------------
	/// The factory sounds of its instrument, in the order its Browse list has them.
	virtual int presets() const = 0;
	/// (2026-12-25, instruments) The param that chooses the instrument of a host that has several (Instruments.inl),
	/// -1 = none; and the one factory sound `i` is made for.
	virtual int modelParam() const { return -1; }
	/// The model param `p` is a setting of, -1 = of all of them (its name in the lists of links).
	virtual int paramModel(int p) const {
		(void) p;
		return -1;
	}
	virtual int presetModel(int i) const {
		(void) i;
		return -1;
	}
	virtual void presetName(int i, char* buf, size_t size) const = 0;
	/// Loads it as its instrument does (scene button, Browse): the same params.
	virtual void loadPreset(int i) = 0;

	// --- pressure ------------------------------------------------------------------
	/// True: the engine takes pressure voice by voice. What it moves, in words.
	virtual bool pressurePerVoice() const { return false; }
	virtual const char* pressureWhat() const = 0;

	// --- what is no param -------------------------------------------------------------
	/// The engine's Shift + strip on its instrument (a modulation wheel, a lever,
	/// a pedal), as a value 0..1 that CANOPEE turns on its MOD tab. nullptr = none.
	virtual const char* wheelName() const { return nullptr; }
	virtual float wheelGet() const { return 0.f; }
	virtual void wheelSet(float v) { (void) v; }
	virtual float wheelStep() const { return 0.f; }  // (corr3) a wheel in steps: the size of one
	/// The bend of its bender, -1..1 of its own range (a note received with a
	/// bend, NoteKeys::feedExpressive). Its instrument's strip, without Shift.
	virtual void bendSet(float amount) { (void) amount; }
	/// (lot1512 ondebasse) True: bendSet takes up to +-12 (two octaves), and
	/// CANOPEE's GLIDE and LEGATO of a sound in MONO ride on it (the engines of the
	/// house). False (the replicas: their bender is their strip): no glide there.
	virtual bool glides() const { return false; }
	/// (lot1512 ondebasse) How far a link's bend went on this engine before the
	/// glide (its own clamp then): 1, two semitones; 12 where it went further.
	virtual float linkReach() const { return 1.f; }
	/// What it holds that is no param, out and in (HostExtras: only its own fields).
	virtual void extrasTo(HostExtras& x) const { (void) x; }
	virtual void playTo(HostPlay& x) const { (void) x; }
	virtual void playFrom(const HostPlay& x) { (void) x; }  // an Undo: nothing to do when nothing moved
	virtual void extrasFrom(const HostExtras& x) { (void) x; }

	// --- (2026-11-23, lot v2 moteurs) its own GEN ------------------------------------------
	/// True: the engine draws a sound of its own (an engine of the house,
	/// OwnPoly.hpp): CANOPEE's DRAW asks it instead of picking a factory sound.
	virtual bool drawsOwn() const { return false; }
	/// A new sound for `role` (Library.hpp CAT_*), from `seed`. False: none.
	virtual bool drawOwn(uint32_t seed, int role) {
		(void) seed;
		(void) role;
		return false;
	}

	// --- (v3 POLLEN / SOURCE) the top row's gestures, the strip, GEN's style --------------
	/// The held gestures of POLLEN's / SOURCE's top row (vox::Gesture bits).
	/// An engine that knows none ignores them (the default).
	virtual void gestures(uint8_t held) { (void) held; }
	/// (corr3) What sounds with no key held and no end (SPEAK's word under FREEZE):
	/// let go, Release closes it; `all` (PANIC) = the keys held too.
	virtual void hush(bool all) { (void) all; }
	/// The param the touch strip moves in POLLEN / SOURCE (POSITION, VOWEL),
	/// -1 = none (the strip then does what it does in CANOPEE).
	virtual int stripParam() const { return -1; }
	/// The GEN style (Lines.hpp GS_*) the next drawOwn() draws for (-1: none).
	virtual void genStyle(int st) { (void) st; }
	/// (moteurs 5) The law of the draw (PushCanopee.hpp kDrawLaw*): what an engine learnt later it draws only from its law on.
	virtual void genLaw(int law) { (void) law; }
	/// (lot 21) How many params it had before law 16: DRAW throws no die for the others by an older law.
	virtual int paramsBefore16() const { return kMaxParams; }
	/// (lot 21) The phrases written by hand (MY 1 .. MY 8), nullptr = none: SPEAK, VOCODER, HARMO say them.
	virtual void lyrics(const voix::Mine* m) { (void) m; }
	/// The param that chooses the phrase, -1 = it says none.
	virtual int phraseParam() const { return -1; }

	// --- (lot 1412) its own words on its pages ------------------------------------------------
	/// What control `id` of its pages reads, with its unit, in its own words
	/// (ONDE: Hz, ms, st, "~" while a link moves it). False: the generic words.
	virtual bool paramText(int id, char* out, size_t size) const {
		(void) id;
		(void) out;
		(void) size;
		return false;
	}
	// --- (corr2 onde, O1) what a number would not keep, by key in the sound -------------
	/// Writes into a snapshot's JSON object (after "params", a "," first) what its
	/// params `v` hold that a number would not keep (ONDE: the sources of its links,
	/// by key). Nothing by default: the engines of before write as they did.
	virtual void writeKeys(json::Writer& w, const float* v) const {
		(void) w;
		(void) v;
	}
	/// And back, after the params were read into `v`: `snap` the snapshot's JSON object.
	virtual void readKeys(const json::Value& snap, float* v) const {
		(void) snap;
		(void) v;
	}
	// --- (corr2 onde, O15, U43) VEL / ENV of each voice -------------------------------------
	/// True: param `id` takes a route of VEL / ENV (core::MSRC_VEL, MSRC_ENV) voice by
	/// voice (each voice its own velocity, its own ENV from its own note). False (the
	/// default): the route moves the whole layer, as before.
	virtual bool voiceParam(int id) const {
		(void) id;
		return false;
	}
	/// (parnote) The same for the sources PER NOTE (core::MSRC_NENV..): param `id`, or one of
	/// ownpoly::VoiceTarget (pitch, loudness, place). Where false the machine refuses the route.
	virtual bool noteParam(int id) const { return voiceParam(id); }
	/// (parnote) The engine's own, when it reads the sources per note and nothing else voice
	/// by voice (the synths, the pianos, the strings); nullptr = none.
	virtual ownpoly::VoiceMod* noteVoices() { return nullptr; }
	const core::NoteMod* noteMod = nullptr;  // their settings, the tempo, the display (the machine's)
	float noteBpm = 120.f;
	float freeBpm = 0.f;  // (corr3) the tempo with Core stopped (no tick comes to measure it), 0 = not said
	float* noteShow = nullptr;
	/// Each pass of MOD (16 samples), before the routes: those of the pass before
	/// let go; `attack` / `decay` the ENV's (seconds, MOD:ENV) each voice follows.
	virtual void voiceRoutesBegin(float attack, float decay) {
		if (ownpoly::VoiceMod* m = noteVoices()) {
			m->begin(attack, decay);
			m->note(noteMod, noteBpm, noteShow);
		}
	}
	/// A route of `src` on param `id`: `depth` of its travel (0..1) at a source of 1,
	/// bent by `curve` (core::RouteCurve).
	virtual void voiceRoute(int id, int src, int curve, float depth) {
		ownpoly::VoiceMod* m = noteVoices();
		if (m && core::noteSource(src) && noteParam(id))
			m->add(id, src, curve, depth, id >= ownpoly::VP_PITCH ? 1.f : hi[id] - lo[id]);
	}

	// --- (lot 19) the volume envelope CANOPEE adds to its engine --------------------------------
	uint8_t envAdds = 0;  // its settings this host has (a bit an EnvSetting)
	/// Once built (makeHost): the settings envAdded() says, after the params of the engine. Settings
	/// of the sound as the others: saved, morphed, locked, moved by the routes and the lanes.
	void addEnv() {
		const uint8_t which = envAdded(engine);
		if (which == 0 || count > kEnvId)
			return;
		for (int i = count; i < kEnvEnd; i++) {  // the ids between: no param
			range(i, 0.f, 0.f, 0);
			extra[i] = 0.f;
		}
		envAdds = which;
		count = kEnvEnd;
		for (int k = 0; k < kEnvCount; k++)
			if (envHas(k))
				range(kEnvId + k, 0.f, 1.f, PF_SOUND);
		envToRest();
	}
	bool envHas(int k) const { return ((envAdds >> k) & 1) != 0; }
	bool envParam(int id) const { return id >= kEnvId && id < kEnvEnd && envHas(id - kEnvId); }
	/// Setting `id` of it at `v` does nothing (and is not written in a file).
	bool envRests(int id, float v) const { return envParam(id) && v == envRest(engine, id - kEnvId); }
	/// All of it at rest: another factory sound, a sound the engine drew.
	void envToRest() {
		for (int k = 0; k < kEnvCount; k++)
			if (envHas(k))
				extra[kEnvId + k] = envRest(engine, k);
	}
	/// Its settings as a page shows them; false: not one of them.
	bool envControl(int id, core::DeviceControl& dc) const {
		static constexpr const char* kNames[kEnvCount] = {"Attack", "Decay", "Sustain", "Release"};
		if (!envParam(id))
			return false;
		dc = core::DeviceControl{id, kNames[id - kEnvId], core::DEV_PERCENT, nullptr};
		return true;
	}
	float envOf(int k) const { return envHas(k) ? extra[kEnvId + k] : envRest(engine, k); }
	/// Handed to the engine's: `decay` (0..1) = the engine's own Decay where it has one; `rate`
	/// calls a second, `calls` since the last time (0: a note is about to start).
	template <class Env>
	void envHand(Env& env, float decay, float rate, int calls) const {
		if (envAdds)
			env.set(envOf(ENV_ATTACK), decay, envOf(ENV_SUSTAIN), envOf(ENV_RELEASE), rate, calls);
	}
};

// --- helpers -------------------------------------------------------------------
inline float sane(float v) { return std::isfinite(v) ? v : 0.f; }
/// (lot 0812B, A16) Shift + strip = the bender on the engines of the house
/// (GRAINS, SPEAK, VP-330, HARMO, CHOIR: it did nothing there): the strip's
/// place as semitones, +-2 as their bendSet (the rest, the centre, = 0). The
/// finger leaving: CANOPEE puts Fine back (applyBend).
inline float stripBendSemis(float x) {
	constexpr float rest = 8192.f / 16383.f;  // push::stripValue(8192)
	float a = x < rest ? (x - rest) / rest : (x - rest) / (1.f - rest);
	a = a < -1.f ? -1.f : (a > 1.f ? 1.f : a);
	return 2.f * a;
}
inline float clamp12(float v) { return v < -12.f ? -12.f : (v > 12.f ? 12.f : v); }
/// A note brought into a keyboard of `lowest`..`highest` by octaves, as the
/// instruments bring a chord note that falls off their keys.
inline int fold(int note, int lowest, int highest) {
	while (note < lowest)
		note += 12;
	while (note > highest)
		note -= 12;
	return note;
}
/// The velocity of a pad as a VELOCITY jack carries it, 0..10 V.
inline float velocityVolts(int v) { return 10.f * static_cast<float>(v < 1 ? 1 : (v > 127 ? 127 : v)) / 127.f; }
/// The Rack ClockDivider of a module: true on the `division`-th call.
inline bool due(int& counter, int division) {
	if (++counter >= division) {
		counter = 0;
		return true;
	}
	return false;
}
/// Pressure on a filter, in octaves at full pressure (per voice or for all).
constexpr float kPressureOctaves = 2.f;

/// What every surface-backed host shares.
template <typename S>
struct SurfaceHost : Host {
	std::unique_ptr<S> s = std::make_unique<S>();
	void attach(int id, int params, int knobs) {
		engine = id;
		count = params;
		knobCount = knobs;
		knob = s->knob;
		for (int i = 0; i < kMaxParams; i++) {
			lo[i] = 0.f;
			hi[i] = 1.f;
			flags[i] = PF_SOUND;
		}
	}
	void render(core::Canvas& cv, const Context& c) const override { s->render(cv, c); }
	void event(const push::PushEvent& e, const Context& c) override { s->onEvent(e, c); }
	/// The notes the pads' way holds (refs), let go one by one.
	void releaseRefs() {
		for (int n = 0; n < 128; n++)
			while (s->refs[n] > 0)
				s->noteOff(n);
	}
	void setSampleRate(float sr) override {
		sampleRate = sr;
		s->setSampleRate(sr);
	}
	/// The strip of its instrument, without Shift, around its rest position.
	void bendSet(float amount) override {
		float rest = push::stripValue(8192);
		float a = amount < -1.f ? -1.f : (amount > 1.f ? 1.f : amount);
		float x = a < 0.f ? rest + a * rest : rest + a * (1.f - rest);
		Context plain;
		s->onEvent(push::PushEvent::stripValue(x), plain);
	}
};

// --- Juno-106 (Juno.cpp) ---------------------------------------------------------
struct JunoHost : SurfaceHost<pushjuno::Surface> {
	JunoHost() {
		namespace d = pushjuno::device;
		attach(E_JUNO, d::kRackParams, pushjuno::P_COUNT);
		for (int i = 0; i < pushjuno::P_COUNT; i++)
			range(i, pushjuno::kParams[i].min, pushjuno::kParams[i].max, PF_SOUND | (pushjuno::kParams[i].stepped ? PF_STEPPED : 0));
		for (int b = 0; b < juno::B_COUNT; b++)
			range(d::kButton + b, 0.f, 1.f, PF_STEPPED);
		range(d::kBender, -1.f, 1.f, 0);
		range(d::kLfoTrig, 0.f, 1.f, PF_STEPPED);
		range(d::kTune, -1.f, 1.f, PF_SOUND);
		range(d::kLevel, 0.f, 2.f, PF_SOUND | PF_STEPPED);
		range(d::kProtect, 0.f, 1.f, PF_STEPPED);
		extra[d::kLevel] = 2.f;
		s->engine.chorus.rests = true;  // (lot 26) no hiss under a silence
	}
	const core::DeviceMap& pages() const override { return pushjuno::device::kMap; }
	int firstParam(int e) const override { return pushjuno::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context&) const override { s->legend(l, shift); }
	void noteOn(int note, int) override { s->noteOn(note); }
	/// (lot1512 son, 10) What VEL / ENV add to each voice's cutoff, octaves (OwnPoly.hpp's JunoVoicesHost).
	virtual void voiceCutoffs(float* octaves) { (void) octaves; }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->engine.gatedVoices(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		namespace d = pushjuno::device;
		if (due(divider, 16)) {
			bool buttons[juno::B_COUNT] = {};
			s->panelPass(buttons, extra[d::kProtect] > 0.5f, false, 16.f / sampleRate);
		}
		s->panelBend = extra[d::kBender];
		s->panelLever = extra[d::kLfoTrig] > 0.5f ? 1.f : 0.f;
		s->tune = extra[d::kTune];
		s->level = static_cast<int>(std::round(extra[d::kLevel]));
		s->hold = false;
		pushjuno::In in;
		// Pressure: the cutoff of each voice on its own (the VCF FREQ cable
		// when it is polyphonic, juno::CvIn::vcfVoice).
		for (int v = 0; v < juno::kVoices; v++) {
			int n = s->engine.voices[v].note;
			in.cv.vcfVoice[v] = n >= 0 && n < 128 ? kPressureOctaves * p.note[n] : 0.f;
		}
		voiceCutoffs(in.cv.vcfVoice);  // (lot1512 son, 10) VEL / ENV voice by voice (JunoVoicesHost)
		pushjuno::Out out = s->process(in, c, true);
		l = out.left;
		r = out.right;
	}
	int presets() const override { return pushjuno::kSounds; }
	void presetName(int i, char* buf, size_t size) const override { pushjuno::Surface::placeName(i, buf, size); }
	void loadPreset(int i) override { s->callSound(i); }
	bool pressurePerVoice() const override { return true; }
	const char* pressureWhat() const override { return "VCF of each voice"; }
	const char* wheelName() const override { return "LFO Lev"; }
	float wheelGet() const override { return s->lever; }
	void wheelSet(float v) override { s->lever = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	/// The strip is its bender here: the lever stays where MOD put it (its instrument lets it go too).
	void event(const push::PushEvent& e, const Context& c) override {
		const float kept = s->lever;
		SurfaceHost<pushjuno::Surface>::event(e, c);
		if (e.type == push::PushEvent::Type::StripTouch)
			s->lever = kept;
	}
	void extrasTo(HostExtras& x) const override { x.junoLever = s->lever; }
	void extrasFrom(const HostExtras& x) override { wheelSet(x.junoLever); }
};

// --- Prophet-5 (Prophet5.cpp) ----------------------------------------------------
struct Prophet5Host : SurfaceHost<pushprophet5::Surface> {
	Prophet5Host() {
		attach(E_PROPHET5, pushprophet5::device::kRackParams, pushprophet5::P_COUNT);
		for (int i = 0; i < count; i++) {
			const prophet5::ParamInfo& info = prophet5::kPanel[i];
			uint8_t f = info.kind == prophet5::BUTTON ? PF_STEPPED : PF_SOUND;
			if (info.kind != prophet5::KNOB)
				f |= PF_STEPPED;
			if (i == prophet5::FREQ_A_PARAM || i == prophet5::FREQ_B_PARAM)
				f |= PF_STEPPED;  // whole semitones, as the module snaps them
			range(i, info.min, info.max, f);
		}
	}
	const core::DeviceMap& pages() const override { return pushprophet5::device::kMap; }
	virtual void voiceMods() {}  // (lot1512 son, 10) OwnPoly.hpp's Prophet5VoicesHost
	int firstParam(int e) const override { return pushprophet5::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int) override { s->noteOn(note); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->gatedVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		s->programPass();
		// Pressure: the MOD wheel, as on its instrument (one filter per voice in
		// the engine, but no way in to one of them alone).
		s->pressure = p.most;
		voiceMods();  // (lot1512 son, 10) VEL / ENV voice by voice (Prophet5VoicesHost)
		pushprophet5::In in;
		prophet5::Outputs out = s->process(in, c, true);
		l = r = out.audio;
	}
	int presets() const override { return pushprophet5::kPresetCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", pushprophet5::kPresets[i].name); }
	void loadPreset(int i) override { s->loadPreset(i); }
	const char* pressureWhat() const override { return "MOD wheel, all notes"; }
	const char* wheelName() const override { return "ModWheel"; }
	float wheelGet() const override { return norm(prophet5::MOD_WHEEL_PARAM); }
	void wheelSet(float v) override { setNorm(prophet5::MOD_WHEEL_PARAM, v); }
};

// --- Jupiter-8 (Jupiter8.cpp) ----------------------------------------------------
struct Jupiter8Host : SurfaceHost<pushjupiter8::Surface> {
	Jupiter8Host() {
		attach(E_JUPITER8, pushjupiter8::device::kRackParams, pushjupiter8::kParams);
		for (int i = 0; i < jupiter8::P_COUNT; i++) {
			const jupiter8::ParamInfo& info = jupiter8::paramInfo(i);
			range(i, info.min, info.max, PF_SOUND | (info.stepped ? PF_STEPPED : 0));
		}
		range(pushjupiter8::kArpDiv, 0.f, 2.f, PF_SOUND | PF_STEPPED);
		flags[jupiter8::P_BENDER] &= static_cast<uint8_t>(~PF_SOUND);
		flags[jupiter8::P_TUNE] &= static_cast<uint8_t>(~PF_SOUND);
	}
	const core::DeviceMap& pages() const override { return pushjupiter8::device::kMap; }
	virtual void voiceMods() {}  // (lot1512 son, 10) OwnPoly.hpp's Jupiter8VoicesHost
	int firstParam(int e) const override { return pushjupiter8::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int) override { s->noteOn(note); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->engine.soundingVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushjupiter8::In in;
		// Pressure: the VCF jack, the eight filters together.
		in.jacks.vcf = kPressureOctaves * p.most;
		voiceMods();  // (lot1512 son, 10) VEL / ENV voice by voice (Jupiter8VoicesHost)
		if (dropFor > 0) {  // (its panel is read again within a few samples)
			dropFor--;
			s->controls.hold = false;
		}
		pushjupiter8::Out out = s->process(in, c, true);
		l = out.left;
		r = out.right;
	}
	int presets() const override { return s->sounds; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", s->soundName[i]); }
	void loadPreset(int i) override { s->callSound(i); }
	const char* pressureWhat() const override { return "VCF jack, all notes"; }
	int dropFor = 0;  // samples: a key tapped is still seen down for one
	void dropHeld() override { dropFor = 8; }
	const char* wheelName() const override { return "LFO Pad"; }
	float wheelGet() const override { return s->stripPad ? s->stripLevel : 0.f; }
	void wheelSet(float v) override {
		if (v > 0.f && v < pushjupiter8::kStripPadFloor)
			v = v < wheelGet() ? 0.f : pushjupiter8::kStripPadFloor;  // (corr3) turned down under the floor: off
		s->stripPad = v > 0.f;
		s->stripLevel = v <= 0.f ? 0.f : (v > 1.f ? 1.f : v);
	}
	/// The BENDER itself: on its instrument the strip is the LFO pad while that one is on, and MOD holds it on.
	void bendSet(float amount) override { s->bend = amount < -1.f ? -1.f : (amount > 1.f ? 1.f : amount); }
	void event(const push::PushEvent& e, const Context& c) override {
		const float rest = push::stripValue(8192);
		if (e.type == push::PushEvent::Type::Strip)
			bendSet(e.strip < rest ? (e.strip - rest) / rest : (e.strip - rest) / (1.f - rest));
		else if (e.type != push::PushEvent::Type::StripTouch)
			SurfaceHost<pushjupiter8::Surface>::event(e, c);
		else if (!e.down)
			s->bend = 0.f;
	}
	void extrasTo(HostExtras& x) const override {
		x.jp8Pressure = s->pressureOn;
		x.jp8ArpKept = s->arpKept;
		x.jp8Pad = wheelGet();
	}
	void playTo(HostPlay& x) const override { x.jp8Pressure = s->pressureOn; }
	void playFrom(const HostPlay& x) override { s->pressureOn = x.jp8Pressure; }
	void extrasFrom(const HostExtras& x) override {
		s->pressureOn = x.jp8Pressure;
		s->arpKept = x.jp8ArpKept;
		wheelSet(x.jp8Pad);
	}
};

// --- PPG Wave 2.2 (Wave.cpp) -----------------------------------------------------
struct WaveHost : SurfaceHost<pushwave::Surface> {
	WaveHost() {
		attach(E_PPG, pushwave::device::kRackParams, pushwave::kPanelParams);
		s->level.off = true;  // (lot 0812B) the twin's trim: Levels.hpp sets CANOPEE's
		for (int i = 0; i < wave22::P_COUNT; i++) {
			const wave22::ParamInfo& info = wave22::kParams[i];
			range(i, info.min, info.max, PF_SOUND | (info.kind != wave22::CONTINUOUS ? PF_STEPPED : 0));
		}
		for (int b = 0; b < wave22::B_COUNT; b++)
			range(wave22::PARAM_BUTTON + b, 0.f, 1.f, PF_STEPPED);
	}
	const core::DeviceMap& pages() const override { return pushwave::device::kMap; }
	int firstParam(int e) const override { return pushwave::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context&) const override { s->legend(l, shift); }
	void noteOn(int note, int v) override { s->noteOn(note, velocityVolts(v)); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->soundingVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (due(divider, 256)) {
			bool down[wave22::B_COUNT];
			for (int b = 0; b < wave22::B_COUNT; b++)
				down[b] = extra[wave22::PARAM_BUTTON + b] > 0.5f;
			s->panelPass(down);
		}
		// Pressure: the TOUCH sensor of its keyboard, as on its instrument.
		s->channelPressure = p.most;
		pushwave::In in;
		pushwave::Out out = s->process(in, c, true);
		l = clamp12(out.left);
		r = clamp12(out.right);
	}
	int presets() const override { return s->factoryCount(); }
	void presetName(int i, char* buf, size_t size) const override { s->soundName(i, buf, size); }
	void loadPreset(int i) override { s->callSound(i); }
	const char* pressureWhat() const override { return "TOUCH sensor, all notes"; }
	const char* wheelName() const override { return "ModWheel"; }
	float wheelGet() const override { return norm(wave22::P_MOD_WHEEL); }
	void wheelSet(float v) override { set(wave22::P_MOD_WHEEL, std::round(63.f * (v < 0.f ? 0.f : (v > 1.f ? 1.f : v)))); }
	float wheelStep() const override { return 1.f / 63.f; }
	void extrasTo(HostExtras& x) const override {
		const wave22::UserWaves& u = s->engine.user;
		x.ppgLoaded = u.loaded;
		x.ppgHasUpper = u.hasUpper;
		std::memcpy(x.ppgLower, u.lower, sizeof(x.ppgLower));
		std::memcpy(x.ppgUpper, u.upper, sizeof(x.ppgUpper));
	}
	void extrasFrom(const HostExtras& x) override {
		wave22::UserWaves& u = s->engine.user;
		u.loaded = x.ppgLoaded;
		u.hasUpper = x.ppgLoaded && x.ppgHasUpper;
		std::memcpy(u.lower, x.ppgLower, sizeof(u.lower));
		std::memcpy(u.upper, x.ppgUpper, sizeof(u.upper));
	}
};

// --- DX7 (DX7.cpp) ---------------------------------------------------------------
struct DX7Host : SurfaceHost<pushdx7::Surface> {
	DX7Host() {
		attach(E_DX7, kView + 1, pushdx7::P_COUNT);
		s->level.off = true;  // (lot 0812B) the twin's trim: Levels.hpp sets CANOPEE's
		for (int id = 0; id < fm7::PARAMS_TOTAL; id++) {
			fm7::ParamSpec spec = fm7::paramSpec(id);  // allocates a name: here only, once
			uint8_t f = spec.integer ? PF_STEPPED : 0;
			if (id < fm7::PARAM_DATA)
				f |= PF_SOUND;
			range(id, spec.min, spec.max, f);
		}
		flags[fm7::PARAM_WHEEL] |= PF_SOUND;
		for (int id = pushdx7::device::kRackParams; id < kView; id++)
			range(id, 0.f, 1.f, 0);  // the names of the pages' controls (X_OP...): no param behind them
		range(kView, 0.f, 5.f, PF_STEPPED);
		extra[kView] = viewSeen = static_cast<float>(s->panel.op);
	}
	// --- (lot 7) THE OPERATOR the pages show ------------------------------------------
	// Before, only the buttons of the DX7 chose it (rows 6-8 of the pads on "+"):
	// from the pages, the mouse or the XL one operator of six could be reached.
	static constexpr int kView = pushdx7::device::X_END;
	static_assert(kView < kMaxParams, "DX7: no room for the operator shown");
	float viewSeen = 0.f;
	int opShown() const { return fm7::clampi(static_cast<int>(std::lround(extra[kView])), 0, 5); }
	/// The operator chosen on a page and the one the DX7's own buttons chose are one thing.
	void follow() {
		if (extra[kView] != viewSeen)
			s->panel.op = opShown();
		else if (s->panel.op != opShown())
			extra[kView] = static_cast<float>(s->panel.op);
		viewSeen = extra[kView];
	}
	int viewParam() const override { return kView; }
	bool viewControl(int id, core::DeviceControl& dc) const override {
		if (id != kView)
			return false;
		dc = core::DeviceControl{kView, "Op", core::DEV_SWITCH, "OP 1|OP 2|OP 3|OP 4|OP 5|OP 6"};
		return true;
	}
	bool paramText(int id, char* out, size_t size) const override {
		if (id != kView)
			return false;
		std::snprintf(out, size, "%d %s", opShown() + 1, s->role(opShown()));  // "3 mod", "1 car", "5 off"
		return true;
	}
	void pageTitle(int pg, char* buf, size_t size) const override {
		const core::DevicePage* p = shownPages().at(pg);
		const char* name = p ? p->name : "";
		if (std::strcmp(name, "OPERATOR") == 0)
			std::snprintf(buf, size, "OPERATOR %d", opShown() + 1);
		else if (std::strcmp(name, "OP SCALING") == 0)
			std::snprintf(buf, size, "OP%d SCALE", opShown() + 1);
		else if (std::strncmp(name, "OP ", 3) == 0)
			std::snprintf(buf, size, "OP%d %s", opShown() + 1, name + 3);
		else
			std::snprintf(buf, size, "%s", name);
	}
	void event(const push::PushEvent& e, const Context& c) override {
		follow();  // a view the mouse just chose, before the buttons
		SurfaceHost::event(e, c);
		follow();
	}
	const core::DeviceMap& pages() const override { return pushdx7::device::kMap; }
	int pageParam(int id) const override { return id == kView ? id : pushdx7::device::paramOf(id, opShown()); }
	int firstParam(int e) const override { return pushdx7::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context&) const override { s->legend(l, shift); }
	void noteOn(int note, int v) override { s->noteOn(note, v); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->gatedVoices(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (due(divider, 512)) {
			bool down[fm7::B_COUNT];
			for (int b = 0; b < fm7::B_COUNT; b++)
				down[b] = knob[fm7::PARAM_BUTTON + b] > 0.5f;
			s->panelPass(down, knob[fm7::PARAM_DATA]);
			follow();  // (lot 7)
		}
		// Pressure: AFTERTOUCH, the DX7's own (one value for the keyboard).
		s->channelPressure = p.most;
		pushdx7::In in;
		pushdx7::Out out = s->process(in, c, true);
		l = r = clamp12(out.audio);
	}
	int presets() const override { return s->factoryCount(); }
	void presetName(int i, char* buf, size_t size) const override { s->soundName(i, buf, size); }
	void loadPreset(int i) override { s->callSound(i); }
	const char* pressureWhat() const override { return "AFTERTOUCH, all notes"; }
	const char* wheelName() const override { return "ModWheel"; }
	float wheelGet() const override { return norm(fm7::PARAM_WHEEL); }
	void wheelSet(float v) override { setNorm(fm7::PARAM_WHEEL, v); }
};

// --- Polysix (Polysix.cpp) -------------------------------------------------------
struct PolysixHost : SurfaceHost<pushp6::Surface> {
	PolysixHost() {
		using namespace pushp6;
		attach(E_POLYSIX, device::kRackParams, P_COUNT);
		const uint8_t S = PF_SOUND | PF_STEPPED;
		range(P_OCTAVE, 0.f, 2.f, S);
		range(P_WAVEFORM, 0.f, 2.f, S);
		range(P_SUB, 0.f, 2.f, S);
		range(P_VCAMODE, 0.f, 1.f, S);
		range(P_ATTENUATOR, 0.f, 10.f, S);
		range(P_MOD, 0.f, 2.f, S);
		range(P_FXMODE, 0.f, 3.f, S);
		range(P_ARPRANGE, 0.f, 2.f, S);
		range(P_ARPMODE, 0.f, 2.f, S);
		range(P_ARPLATCH, 0.f, 1.f, S);
		for (int b = 0; b < p6::B_COUNT; b++)
			range(P_BUTTON + b, 0.f, 1.f, PF_STEPPED);
		range(P_OUTPUT, 0.f, 2.f, S);
		range(P_TUNE, -1.f, 1.f, PF_SOUND);
		range(P_BEND, -1.f, 1.f, 0);
		range(P_TAPE, 0.f, 1.f, PF_STEPPED);  // TAPE: not reproduced, it does nothing (its own test leaves it out too)
		range(P_WRITEENABLE, 0.f, 1.f, S);
		range(P_ARPDIV, 0.f, 2.f, S);
	}
	const core::DeviceMap& pages() const override { return pushp6::device::kMap; }
	virtual void voiceCutoffs(float* volts) { (void) volts; }  // (lot1512 son, 10) OwnPoly.hpp's PolysixVoicesHost
	int firstParam(int e) const override { return pushp6::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	// (lot 0812B couleur, A19) The Polysix's 61 keys go from C2 (36) to C7: a note
	// off them came to nothing (its basses mute in A1, a SPLIT or the pads below
	// C2 silent). It comes back by octaves, as the Polysix alone does with the
	// notes of its chords (PushPolysix.hpp, padDown).
	static int onKeys(int note) {
		while (note < pushp6::kLowestKey)
			note += 12;
		while (note > pushp6::kHighestKey)
			note -= 12;
		return note;
	}
	void noteOn(int note, int) override { s->noteOn(onKeys(note)); }
	void noteOff(int note) override { s->noteOff(onKeys(note)); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->engine.assigner.gatedVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (due(divider, 16))
			s->panelPass(16.f / sampleRate);
		pushp6::In in;
		// Pressure: the cutoff of each voice on its own (the fcM IN cable when it
		// is polyphonic, p6::CvIn::fcmVoice), at one octave per volt.
		const p6::Assigner& a = s->engine.assigner;
		for (int v = 0; v < p6::kVoices; v++) {
			int key = a.owner[v];
			int n = key >= 0 && key < p6::kKeys ? key + p6::kLowestNote : -1;
			in.cv.fcmVoice[v] = n >= 0 && n < 128 ? kPressureOctaves * p.note[n] : 0.f;
		}
		voiceCutoffs(in.cv.fcmVoice);  // (lot1512 son, 10) VEL / ENV voice by voice (PolysixVoicesHost)
		pushp6::Out out = s->process(in, c, true);
		l = r = out.out;
	}
	int presets() const override { return p6::kPrograms; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%c%d", 'A' + i / 8, 1 + i % 8); }
	void loadPreset(int i) override { s->callProgram(i); }
	bool pressurePerVoice() const override { return true; }
	const char* pressureWhat() const override { return "VCF of each voice"; }
	void dropHeld() override {
		s->engine.assigner.dropKept();
		s->engine.assigner.settle();
	}
	const char* wheelName() const override { return "MG Wheel"; }
	float wheelGet() const override { return norm(pushp6::P_MGWHEEL); }
	void wheelSet(float v) override { setNorm(pushp6::P_MGWHEEL, v); }
	void extrasTo(HostExtras& x) const override {
		const p6::Assigner& a = s->engine.assigner;
		x.p6Mode = static_cast<int>(a.mode);
		x.p6Hold = a.hold;
		x.p6Arp = a.arp;
		x.p6ChordSize = a.chordSize;
		for (int v = 0; v < 6; v++)
			x.p6Chord[v] = a.chord[v];
	}
	void extrasFrom(const HostExtras& x) override {
		p6::Assigner& a = s->engine.assigner;
		a.mode = static_cast<p6::AssignMode>(x.p6Mode < 0 ? 0 : (x.p6Mode > 2 ? 2 : x.p6Mode));
		a.hold = x.p6Hold;
		a.arp = x.p6Arp;
		a.chordSize = x.p6ChordSize < 1 ? 1 : (x.p6ChordSize > 6 ? 6 : x.p6ChordSize);
		for (int v = 0; v < 6; v++)
			a.chord[v] = x.p6Chord[v];
	}
	void playTo(HostPlay& x) const override {
		const p6::Assigner& a = s->engine.assigner;
		x.p6Mode = static_cast<int>(a.mode);
		x.p6Hold = a.hold;
		x.p6Arp = a.arp;
		x.p6ChordSize = a.chordSize;
		for (int v = 0; v < 6; v++)
			x.p6Chord[v] = a.chord[v];
	}
	/// By its own switches: no voice stays open.
	void playFrom(const HostPlay& x) override {
		p6::Assigner& a = s->engine.assigner;
		bool chord = a.chordSize != x.p6ChordSize;
		a.chordSize = x.p6ChordSize;
		for (int v = 0; v < 6; v++) {
			chord = chord || a.chord[v] != x.p6Chord[v];
			a.chord[v] = x.p6Chord[v];
		}
		const p6::AssignMode mode = static_cast<p6::AssignMode>(x.p6Mode);
		if (a.mode != mode)
			a.setMode(mode);
		else if (chord && mode == p6::CHORD)
			a.restrike();
		a.setArp(x.p6Arp);
		a.setHold(x.p6Hold);
	}
};

// --- Solina (Solina.cpp) ---------------------------------------------------------
struct SolinaHost : SurfaceHost<pushsolina::Surface> {
	SolinaHost() {
		using namespace pushsolina;
		attach(E_SOLINA, P_COUNT, P_COUNT);
		for (int t = 0; t < kTabs; t++)
			range(P_CONTRA_BASS + t, 0.f, 1.f, PF_SOUND | PF_STEPPED);
		range(P_MODULATION, 0.f, 1.f, PF_SOUND | PF_STEPPED);
		range(P_TUNING, -kTuningRange, kTuningRange, PF_SOUND);
	}
	core::DeviceMap none;  // the Solina has no page after its first: its instrument has none
	const core::DeviceMap& pages() const override { return none; }
	int firstParam(int e) const override { return pushsolina::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context&) const override { s->legend(l, shift); }
	static int key(int note) { return fold(note, pushsolina::kLowestKey, pushsolina::kHighestKey) - pushsolina::kLowestKey; }
	// (lot 19) DECAY and SUSTAIN: one envelope for all the keys, as its CRESCENDO; each key starts
	// it again. The CRESCENDO (its capacitor: 0.55 s) goes first.
	ownpoly::AddedEnv<1> own;
	int envTick = 0;
	void envRun(int samples) { envHand(own, envOf(ENV_DECAY), sampleRate, samples); }
	void noteOn(int note, int) override {
		envRun(0);
		own.start(0, true, static_cast<int>(1.1f * get(pushsolina::P_CRESCENDO) * sampleRate));
		s->keyOn(key(note));
	}
	void noteOff(int note) override { s->keyOff(key(note)); }
	void releaseNotes() override {
		for (int k = 0; k < pushsolina::kPanelKeys; k++)
			while (s->refs[k] > 0)
				s->keyOff(k);
	}
	int gated() const override {
		int n = 0;
		for (int k = 0; k < pushsolina::kPanelKeys; k++)
			n += s->refs[k] > 0;
		return n;
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushsolina::In in;
		// Pressure: a swell of the CRESCENDO amplifier (its AMP jack, 1 = no
		// cable), up to +3 dB, all keys: the divide-down organ has one.
		in.amp = 1.f + 0.4f * p.most;
		pushsolina::Out out = s->process(in, c, true);
		l = out.left;
		r = out.right;
		if (--envTick <= 0) {
			envTick = 16;
			envRun(16);
		}
		if (own.on) {
			const float g = own.next(0);
			l *= g;
			r *= g;
		}
	}
	int presets() const override { return pushsolina::kPresetCount; }  // (v10, pass 2) none before
	void presetName(int i, char* buf, size_t size) const override {
		std::snprintf(buf, size, "%s", i >= 0 && i < pushsolina::kPresetCount ? pushsolina::kPresets[i].name : "");
	}
	void loadPreset(int i) override { s->loadPreset(i); }
	const char* pressureWhat() const override { return "swell (AMP), all keys"; }
	const char* wheelName() const override { return "Pedal"; }
	float wheelGet() const override { return s->pedal; }
	void wheelSet(float v) override { s->pedal = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	void bendSet(float) override {}  // its strip is the pedal: no bender
	float pedalWas = 1.f;
	void event(const push::PushEvent& e, const Context& c) override {
		const bool touch = e.type == push::PushEvent::Type::StripTouch;
		if (touch && e.down)
			pedalWas = s->pedal;
		SurfaceHost<pushsolina::Surface>::event(e, c);
		if (touch && !e.down)
			s->pedal = pedalWas;  // back where MOD put it, not full open
	}
	void extrasTo(HostExtras& x) const override { x.solinaPedal = s->pedal; }
	void extrasFrom(const HostExtras& x) override { s->pedal = x.solinaPedal; }
};

// --- Virus B (Virus.cpp) ---------------------------------------------------------
struct VirusHost : SurfaceHost<pushvirus::Surface> {
	VirusHost() {
		attach(E_VIRUS, pushvirus::device::kRackParams, pushvirus::P_COUNT);
		for (int i = 0; i < count; i++) {
			const virusb::ParamInfo& info = virusb::kParams[i];
			range(i, info.min, info.max, PF_SOUND | (info.steps ? PF_STEPPED : 0));
		}
	}
	const core::DeviceMap& pages() const override { return pushvirus::device::kMap; }
	int firstParam(int e) const override { return pushvirus::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int v) override { s->noteOn(note, velocityVolts(v)); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->soundingVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		// Pressure: the MOD wheel, as on its instrument.
		s->pressure = p.most;
		pushvirus::In in;
		pushvirus::Out out = s->process(in, c, true);
		l = out.left;
		r = out.right;
	}
	int presets() const override { return s->presets; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", s->presetShortName(i)); }
	void loadPreset(int i) override { s->callPreset(i); }
	const char* pressureWhat() const override { return "MOD wheel, all notes"; }
	const char* wheelName() const override { return "ModWheel"; }
	float wheelGet() const override { return s->wheel; }
	void wheelSet(float v) override { s->wheel = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	void extrasTo(HostExtras& x) const override { x.virusWheel = s->wheel; }
	void extrasFrom(const HostExtras& x) override { s->wheel = x.virusWheel; }
};

// --- JP-8000 (JP8000.cpp) --------------------------------------------------------
struct JP8000Host : SurfaceHost<pushjp8000::Surface> {
	JP8000Host() {
		attach(E_JP8000, pushjp8000::device::kRackParams, pushjp8000::P_COUNT);
		for (int i = 0; i < count; i++) {
			const jp8000::ParamInfo& info = jp8000::kParams[i];
			range(i, info.min, info.max, PF_SOUND | (info.steps ? PF_STEPPED : 0));
		}
	}
	// Its pages are named after the waveforms of the two oscillators (the same
	// params at the same places in every set), as its module asks.
	const core::DeviceMap& pages() const override { return pushjp8000::device::mapFor(s->wave1(), s->wave2()); }
	int pageMaps() const override { return jp8000::W1_COUNT * jp8000::W2_COUNT; }  // (lot 7)
	const core::DeviceMap& pageMap(int i) const override { return pushjp8000::device::mapFor(i / jp8000::W2_COUNT, i % jp8000::W2_COUNT); }
	int firstParam(int e) const override { return pushjp8000::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int v) override { s->noteOn(note, pushjp8000::padVelocity(v)); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->soundingVoices(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushjp8000::In in;
		// Pressure: the modulation lever (its MOD jack), all notes.
		in.jacks.mod = 10.f * p.most;
		pushjp8000::Out out = s->process(in, c, true);
		if (dropFor > 0) {
			dropFor--;
			s->engine.arp.release();
		}
		l = out.left;
		r = out.right;
	}
	int presets() const override { return s->sounds; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", s->soundName[i]); }
	void loadPreset(int i) override { s->callSound(i); }
	int dropFor = 0;  // samples: a key tapped is still seen down for one
	void dropHeld() override { dropFor = 8; }
	const char* pressureWhat() const override { return "MOD lever, all notes"; }
	const char* wheelName() const override { return "Lever"; }
	float wheelGet() const override { return s->lever; }
	void wheelSet(float v) override { s->lever = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	void extrasTo(HostExtras& x) const override {
		x.jp8kPressure = s->pressureOn;
		x.jp8kLever = s->lever;
	}
	void extrasFrom(const HostExtras& x) override {
		s->pressureOn = x.jp8kPressure;
		s->lever = x.jp8kLever;
	}
	void playTo(HostPlay& x) const override { x.jp8kPressure = s->pressureOn; }
	void playFrom(const HostPlay& x) override { s->pressureOn = x.jp8kPressure; }
};

// --- CZ-101 (CZ101.cpp) ----------------------------------------------------------
struct CZ101Host : SurfaceHost<pushcz101::Surface> {
	int division = 1;
	CZ101Host() {
		attach(E_CZ101, kView + 1, pushcz101::P_COUNT);
		s->level.off = true;  // (lot 0812B) the twin's trim: Levels.hpp sets CANOPEE's
		for (int id = 0; id < cz101::PARAMS_TOTAL; id++) {
			cz101::ParamSpec spec = cz101::paramSpec(id);  // allocates a name: here only, once
			uint8_t f = spec.integer ? PF_STEPPED : 0;
			if (id < cz101::PARAM_BUTTON && id != cz101::PARAM_BEND)
				f |= PF_SOUND;
			range(id, spec.min, spec.max, f);
		}
		for (int b = 0; b < cz101::B_COUNT; b++)
			range(cz101::PARAM_BUTTON + b, 0.f, 1.f, PF_STEPPED);
		for (int id = pushcz101::device::kRackParams; id < kView; id++)
			range(id, 0.f, 1.f, 0);  // the names of the pages' controls (X_ENV, X_LINE...): no param behind them
		range(kView, 0.f, 5.f, PF_STEPPED);
		// The amplitude of line 1: what one looks for first (the panel opens on the DCW).
		extra[kView] = viewSeen = 0.f;
		s->panel.line = 0;
		s->panel.kind = cz101::ENV_DCA;
		selectSeen = s->lineSelect();
	}
	// --- (lot 7) THE ENVELOPE the pages show -------------------------------------------
	// Six envelopes of eight steps: the amplitude (DCA), the wave (DCW: its
	// brightness) and the pitch (DCO) of each line. Before, only the buttons of
	// the CZ-101 chose it (rows 6-8 of the pads on "+"), and it opened on the DCW
	// of line 1: from the pages, the mouse or the XL the DCA was out of reach.
	static constexpr int kView = pushcz101::device::X_END;
	static constexpr int kViewSus = kView + 1, kViewEnd = kView + 2;  // the sustain and the last step of the envelope shown
	static_assert(kView < kMaxParams, "CZ-101: no room for the envelope shown");
	static constexpr const char* kViewNames = "DCA1 AMP|DCW1 WAV|DCO1 PIT|DCA2 AMP|DCW2 WAV|DCO2 PIT";
	float viewSeen = 0.f;
	int selectSeen = 0;
	int viewNow() const { return cz101::clampi(static_cast<int>(std::lround(extra[kView])), 0, 5); }
	int lineShown() const { return viewNow() / 3; }
	int kindShown() const { return cz101::ENV_DCA - viewNow() % 3; }
	/// The envelope chosen on a page and the one the CZ-101's own buttons chose are one thing;
	/// a sound that plays the other line only brings the view to that line.
	void heldFollow() override { s->heldFollows = true; }
	float turned(int id, float from, float to) override {  // a hand on its pages: heard on the notes held too
		heldFollow();
		return SurfaceHost::turned(id, from, to);
	}
	void follow() {
		if (extra[kView] != viewSeen) {
			s->panel.line = lineShown();
			s->panel.kind = kindShown();
		}
		else if (s->line() != lineShown() || s->kind() != kindShown())
			extra[kView] = static_cast<float>(3 * s->line() + cz101::ENV_DCA - s->kind());
		if (s->lineSelect() != selectSeen) {
			selectSeen = s->lineSelect();
			if (!s->lineHeard(lineShown()) && s->lineHeard(1 - lineShown())) {
				extra[kView] = static_cast<float>(3 * (1 - lineShown()) + viewNow() % 3);
				s->panel.line = lineShown();
			}
		}
		viewSeen = extra[kView];
	}
	int viewParam() const override { return kView; }
	bool viewControl(int id, core::DeviceControl& dc) const override {
		if (id == kView)
			dc = core::DeviceControl{kView, "Env", core::DEV_SWITCH, kViewNames};
		else if (id == kViewSus)
			dc = core::DeviceControl{kViewSus, "Sus Step", core::DEV_SWITCH, pushcz101::device::kSustain};
		else if (id == kViewEnd)
			dc = core::DeviceControl{kViewEnd, "End Step", core::DEV_SWITCH, pushcz101::device::kEnd};
		else
			return false;
		return true;
	}
	bool viewCovers(int id) const override { return id >= pushcz101::device::xline(2) && id <= pushcz101::device::xline(7); }
	void pageTitle(int pg, char* buf, size_t size) const override {
		static const char* const kKind[3] = {"DCO", "DCW", "DCA"};
		const core::DevicePage* p = shownPages().at(pg);
		const char* name = p ? p->name : "";
		if (std::strncmp(name, "ENV ST", 6) == 0)  // "DCA1 ST1-3"
			std::snprintf(buf, size, "%s%d %s", kKind[kindShown()], lineShown() + 1, name + 4);
		else if (std::strcmp(name, "LINE") == 0)
			std::snprintf(buf, size, "LINE %d", lineShown() + 1);
		else
			std::snprintf(buf, size, "%s", name);
	}
	void viewHint(char* buf, size_t size) const override {
		if (size)
			buf[0] = 0;
		if (!s->lineHeard(lineShown()))
			std::snprintf(buf, size, "LINE %d is silent (Line Sel)", lineShown() + 1);
	}
	void event(const push::PushEvent& e, const Context& c) override {
		follow();  // a view the mouse just chose, before the buttons
		SurfaceHost::event(e, c);
		follow();
	}
	const core::DeviceMap& pages() const override { return pushcz101::device::kMap; }
	int pageParam(int id) const override {
		if (id == kView)
			return id;
		if (id == kViewSus)
			return cz101::sustainParam(lineShown(), kindShown());
		if (id == kViewEnd)
			return cz101::endParam(lineShown(), kindShown());
		return pushcz101::device::paramOf(id, lineShown(), kindShown());
	}
	int firstParam(int e) const override { return pushcz101::encoderParam(e, lineShown()); }
	void legend(core::Legend& l, bool shift, const Context&) const override { s->legend(l, shift); }
	void noteOn(int note, int v) override { s->noteOn(note, pushcz101::Surface::velocityVolts(v)); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->gatedNotes(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void setSampleRate(float sr) override {
		SurfaceHost::setSampleRate(sr);
		int d = static_cast<int>(sr / cz101::Panel::kUpdatesPerSecond);
		division = d > 1 ? d : 1;
	}
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		if (due(divider, division)) {
			bool down[cz101::B_COUNT];
			for (int b = 0; b < cz101::B_COUNT; b++)
				down[b] = knob[cz101::PARAM_BUTTON + b] > 0.5f;
			s->panelPass(down);
			follow();  // (lot 7)
		}
		// Pressure: the depth of the vibrato, as on its instrument.
		s->channelPressure = p.most;
		pushcz101::In in;
		pushcz101::Out out = s->process(in, c, true);
		l = r = clamp12(out.audio);
	}
	int presets() const override { return s->factoryCount(); }
	void presetName(int i, char* buf, size_t size) const override { s->soundName(i, buf, size); }
	void loadPreset(int i) override { s->callSound(i); }
	const char* pressureWhat() const override { return "vibrato depth, all notes"; }
	const char* wheelName() const override { return "Vib Dep"; }
	float wheelGet() const override { return s->vibWheel; }
	void wheelSet(float v) override { s->vibWheel = v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	void extrasTo(HostExtras& x) const override {
		x.czVibrato = s->vibWheel;
		x.czMemory = true;
		for (int i = 0; i < pushcz101::kPlaces && i < 32; i++)
			cz101::toneToBytes(s->memory[i], x.czBytes[i]);
	}
	void extrasFrom(const HostExtras& x) override {
		s->vibWheel = x.czVibrato;
		if (x.czMemory)
			for (int i = 0; i < pushcz101::kPlaces && i < 32; i++)
				cz101::toneFromBytes(x.czBytes[i], s->memory[i]);
	}
};

// --- PS-3100 (PS3100.cpp) --------------------------------------------------------
struct PS3100Host : SurfaceHost<pushps3100::Surface> {
	PS3100Host() {
		attach(E_PS3100, pushps3100::device::kRackParams, pushps3100::P_COUNT);
		for (int i = 0; i < count; i++) {
			const ps3100::ParamInfo& info = ps3100::kPanel[i];
			range(i, info.min, info.max, PF_SOUND | (info.kind == ps3100::SWITCH ? PF_STEPPED : 0));
		}
		// What the module sets apart from the table (PS3100.cpp).
		range(ps3100::COARSE_PARAM, -1.f, 1.f, PF_SOUND);
		range(ps3100::FINE_PARAM, -1.f, 1.f, PF_SOUND);
		range(ps3100::WHEEL_PARAM, -1.f, 1.f, PF_SOUND);
		for (int t = 0; t < 12; t++)
			range(ps3100::TEMPER_PARAM + t, -1.f, 1.f, PF_SOUND);
		flags[ps3100::MOMENTARY_PARAM] &= static_cast<uint8_t>(~PF_SOUND);
	}
	const core::DeviceMap& pages() const override { return pushps3100::device::kMap; }
	int firstParam(int e) const override { return s->encoderParam(e); }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	static int key(int note) { return fold(note, pushps3100::kLowestKey, pushps3100::kHighestKey) - pushps3100::kLowestKey; }
	void noteOn(int note, int) override { s->keyOn(key(note)); }
	void noteOff(int note) override { s->keyOff(key(note)); }
	void releaseNotes() override {
		for (int k = 0; k < pushps3100::kKeys; k++)
			while (s->refs[k] > 0)
				s->keyOff(k);
	}
	int gated() const override { return s->keysDown(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushps3100::In in;
		// Pressure: the PEAK jack (the sweep of the three resonators through EXT
		// MOD), all keys. Without pressure the jack stays unplugged.
		if (p.most > 0.f) {
			in.jacks.on[ps3100::IN_PEAK] = true;
			in.jacks.v[ps3100::IN_PEAK] = 5.f * p.most;
		}
		pushps3100::Out out = s->process(in, c, true);
		l = r = s->coreOut(out);
	}
	int presets() const override { return pushps3100::kPresetCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", pushps3100::kPresets[i].name); }
	void loadPreset(int i) override { s->loadPreset(i); }
	void dropHeld() override {
		for (auto& k : s->engine.keys)
			k.unlatch();
	}
	const char* pressureWhat() const override { return "resonator sweep, all"; }
	const char* wheelName() const override { return "Wheel"; }
	float wheelGet() const override { return norm(ps3100::WHEEL_PARAM); }
	void wheelSet(float v) override { setNorm(ps3100::WHEEL_PARAM, v); }
	void bendSet(float) override {}  // its strip is the wheel: no bender
};

// --- Mono/Poly (MonoPoly.cpp) ----------------------------------------------------
struct MonoPolyHost : SurfaceHost<pushmonopoly::Surface> {
	MonoPolyHost() {
		attach(E_MONOPOLY, pushmonopoly::device::kRackParams, pushmonopoly::P_COUNT);
		for (int i = 0; i < monopoly::PARAMS_LEN; i++) {
			const monopoly::ParamInfo& info = monopoly::kPanel[i];
			range(i, info.min, info.max, PF_SOUND | (info.kind == monopoly::SWITCH ? PF_STEPPED : 0));
		}
		range(pushmonopoly::P_CLOCK, 0.f, 3.f, PF_SOUND | PF_STEPPED);
		flags[monopoly::BEND_WHEEL_PARAM] &= static_cast<uint8_t>(~PF_SOUND);
	}
	const core::DeviceMap& pages() const override { return pushmonopoly::device::kMap; }
	int firstParam(int e) const override { return pushmonopoly::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int) override { s->noteOn(note); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->held(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushmonopoly::In in;
		// Pressure: VCF CM IN, the one filter of the machine.
		in.jacks.fcmIn = 2.f * p.most;
		float& hold = s->knob[monopoly::HOLD_PARAM];
		const float held = hold;
		if (dropFor > 0) {
			dropFor--;
			hold = 0.f;
		}
		monopoly::Outputs out = s->process(in, c, true);
		hold = held;
		l = r = out.audio;
	}
	int presets() const override { return pushmonopoly::kPresetCount; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", pushmonopoly::kPresets[i].name); }
	void loadPreset(int i) override { s->loadPreset(i); }
	int dropFor = 0;  // samples: a key tapped is still seen down for one
	void dropHeld() override { dropFor = 8; }
	const char* pressureWhat() const override { return "VCF (one filter)"; }
	const char* wheelName() const override { return "MG1 Whl"; }
	float wheelGet() const override { return norm(monopoly::MG_WHEEL_PARAM); }
	void wheelSet(float v) override { setNorm(monopoly::MG_WHEEL_PARAM, v); }
	void extrasTo(HostExtras& x) const override {
		for (int i = 0; i < 4; i++) {
			x.mpOn[i] = s->engine.assigner.chordOn[i];
			x.mpOffset[i] = s->engine.assigner.chordOffset[i];
		}
	}
	void extrasFrom(const HostExtras& x) override {
		for (int i = 0; i < 4; i++) {
			s->engine.assigner.chordOn[i] = x.mpOn[i];
			s->engine.assigner.chordOffset[i] = x.mpOffset[i];
		}
	}
	void playTo(HostPlay& x) const override {
		for (int i = 0; i < 4; i++) {
			x.mpOn[i] = s->engine.assigner.chordOn[i];
			x.mpOffset[i] = s->engine.assigner.chordOffset[i];
		}
	}
	void playFrom(const HostPlay& x) override {
		for (int i = 0; i < 4; i++) {
			s->engine.assigner.chordOn[i] = x.mpOn[i];
			s->engine.assigner.chordOffset[i] = x.mpOffset[i];
		}
	}
};

// --- Nord Lead 2 (NordLead.cpp) --------------------------------------------------
struct NordLeadHost : SurfaceHost<pushnordlead::Surface> {
	NordLeadHost() {
		attach(E_NORDLEAD, pushnordlead::device::kRackParams, pushnordlead::kParams);
		for (int i = 0; i < lead2::P_COUNT; i++) {
			const lead2::ParamInfo& info = lead2::paramInfo(i);
			range(i, info.min, info.max, PF_SOUND | (info.stepped ? PF_STEPPED : 0));
		}
		range(pushnordlead::kArpDiv, 0.f, 2.f, PF_SOUND | PF_STEPPED);
		flags[lead2::P_BEND] &= static_cast<uint8_t>(~PF_SOUND);  // the pitch stick springs back: the strip
	}
	const core::DeviceMap& pages() const override { return pushnordlead::device::kMap; }
	int firstParam(int e) const override { return pushnordlead::kEncoderParam[e]; }
	void legend(core::Legend& l, bool shift, const Context& c) const override { s->legend(l, shift, c); }
	void noteOn(int note, int v) override { s->noteOn(note, pushnordlead::padVelocity(v)); }
	void noteOff(int note) override { s->noteOff(note); }
	void releaseNotes() override { releaseRefs(); }
	int gated() const override { return s->engine.sounding(); }
	void tick(int64_t t, const Context& c) override { s->onTick(t, c); }
	void transportReset() override { s->onTransportReset(); }
	void process(const Context& c, const Pressure& p, float& l, float& r) override {
		pushnordlead::In in;
		// Pressure: the modulation wheel (its WHEEL jack), where "Wheel To" sends it.
		in.jacks.wheel = 10.f * p.most;
		pushnordlead::Out out = s->process(in, c, true);
		l = out.left;
		r = out.right;
	}
	int presets() const override { return s->sounds; }
	void presetName(int i, char* buf, size_t size) const override { std::snprintf(buf, size, "%s", s->soundName[i]); }
	void loadPreset(int i) override { s->callSound(i); }
	const char* pressureWhat() const override { return "MOD wheel, all notes"; }
	const char* wheelName() const override { return "Wheel"; }
	float wheelGet() const override { return norm(lead2::P_WHEEL); }
	void wheelSet(float v) override { setNorm(lead2::P_WHEEL, v); }
	void extrasTo(HostExtras& x) const override { x.nlPressure = s->pressureOn; }
	void playTo(HostPlay& x) const override { x.nlPressure = s->pressureOn; }
	void playFrom(const HostPlay& x) override { s->pressureOn = x.nlPressure; }
	void extrasFrom(const HostExtras& x) override { s->pressureOn = x.nlPressure; }
};

}  // namespace canopee

// (2026-11-17, lot SONS3) CANOPEE's own synthesizers.
#include "SynthsHosts.hpp"

// (2026-11-17, lot SONS2) CANOPEE's own keyboards.
#include "KeysHosts.hpp"

namespace canopee {

inline std::unique_ptr<Host> makeChoirHost(int id);  // (SONS2 voix) Choir.hpp
inline std::unique_ptr<Host> makeBowedHost(int id);  // (SONS3) AcousticHosts.hpp
inline std::unique_ptr<Host> makeWindsHost(int id);

inline std::unique_ptr<Host> makePianoHost(int id);  // (SONS4 cordes) CordesHosts.hpp
inline std::unique_ptr<Host> makePluckHost(int id);
inline std::unique_ptr<Host> makeMalletHost(int id);
inline std::unique_ptr<Host> makeDronesHost(int id);  // (réanalyse 3) Drones.hpp
inline std::unique_ptr<Host> makeVectorHost(int id);   // (v2 moteurs) Vector.hpp
inline std::unique_ptr<Host> makeAddPolyHost(int id);  // AddPoly.hpp
inline std::unique_ptr<Host> makePolySemHost(int id);  // PolySem.hpp
inline std::unique_ptr<Host> makeCs80Host(int id);     // Cs80.hpp
inline std::unique_ptr<Host> makePollenHost(int id);   // (v3 POLLEN) Pollen.hpp
inline std::unique_ptr<Host> makeVocoderHost(int id);  // (v3 SOURCE) SourceHosts.hpp
inline std::unique_ptr<Host> makeSpeakHost(int id);
inline std::unique_ptr<Host> makeHarmoHost(int id);
inline std::unique_ptr<Host> makeTerrainHost(int id);  // (lot 0312) Terrain.hpp
inline std::unique_ptr<Host> makeOndeHost(int id);     // (lot 1412) OndeHost.hpp
inline std::unique_ptr<Host> makeTx81zHost(int id);    // (lot 2412 moteurs) Tx81zPoly.hpp
inline std::unique_ptr<Host> makeFarfisaHost(int id);  // Farfisa.hpp
inline std::unique_ptr<Host> makeRareHost(int id);     // Rarities.hpp
inline std::unique_ptr<Host> makeScannedHost(int id);  // (lot 2412 moteurs 3) ScannedPoly.hpp
inline std::unique_ptr<Host> makeEightiesHost(int id);  // Eighties.hpp
inline std::unique_ptr<Host> makeDigitalHost(int id);   // Digital.hpp
inline std::unique_ptr<Host> makeJunoHost();            // (lot1512 son, 10) OwnPoly.hpp
inline std::unique_ptr<Host> makeProphet5Host();        // (lot1512 son, 10) OwnPoly.hpp
inline std::unique_ptr<Host> makeJupiter8Host();        // (lot1512 son, 10) OwnPoly.hpp
inline std::unique_ptr<Host> makePolysixHost();         // (lot1512 son, 10) OwnPoly.hpp

/// A host of each engine: built once, on the thread that builds the module.
inline std::unique_ptr<Host> makeBareHost(int engine) {
	switch (engine) {
		case E_JUNO: return makeJunoHost();  // (lot1512 son, 10) JunoVoicesHost, OwnPoly.hpp
		case E_PROPHET5: return makeProphet5Host();  // (lot1512 son, 10) OwnPoly.hpp
		case E_JUPITER8: return makeJupiter8Host();  // (lot1512 son, 10) OwnPoly.hpp
		case E_PPG: return std::make_unique<WaveHost>();
		case E_DX7: return std::make_unique<DX7Host>();
		case E_POLYSIX: return makePolysixHost();  // (lot1512 son, 10) OwnPoly.hpp
		case E_SOLINA: return std::make_unique<SolinaHost>();
		case E_VIRUS: return std::make_unique<VirusHost>();
		case E_JP8000: return std::make_unique<JP8000Host>();
		case E_CZ101: return std::make_unique<CZ101Host>();
		case E_PS3100: return std::make_unique<PS3100Host>();
		case E_MONOPOLY: return std::make_unique<MonoPolyHost>();
		case E_NORDLEAD: return std::make_unique<NordLeadHost>();
		case E_TINE: return std::make_unique<EpHost>(E_TINE);
		case E_REED: return std::make_unique<EpHost>(E_REED);
		case E_ORGAN: return std::make_unique<OrganHost>();
		case E_CHOIR: return makeChoirHost(E_CHOIR);  // (SONS2 voix)
		case E_CHIP: return std::make_unique<ChipHost>();
		case E_HOOVER: return std::make_unique<HooverHost>();
		case E_BOWED: return makeBowedHost(E_BOWED);
		case E_WINDS: return makeWindsHost(E_WINDS);
		case E_PIANO: return makePianoHost(E_PIANO);  // (SONS4 cordes)
		case E_PLUCK: return makePluckHost(E_PLUCK);
		case E_MALLET: return makeMalletHost(E_MALLET);
		case E_DRONES: return makeDronesHost(E_DRONES);  // (réanalyse 3)
		case E_VECTOR: return makeVectorHost(E_VECTOR);  // (v2 moteurs)
		case E_ADDITIVE: return makeAddPolyHost(E_ADDITIVE);
		case E_POLYSEM: return makePolySemHost(E_POLYSEM);
		case E_CS80: return makeCs80Host(E_CS80);
		case E_GRAINS: return makePollenHost(E_GRAINS);  // (v3 POLLEN / SOURCE)
		case E_VOCODER: return makeVocoderHost(E_VOCODER);
		case E_SPEAK: return makeSpeakHost(E_SPEAK);
		case E_HARMO: return makeHarmoHost(E_HARMO);
		case E_TERRAIN: return makeTerrainHost(E_TERRAIN);  // (lot 0312)
		case E_ONDE: return makeOndeHost(E_ONDE);  // (lot 1412)
		case E_TX81Z: return makeTx81zHost(E_TX81Z);  // (lot 2412 moteurs)
		case E_FARFISA: return makeFarfisaHost(E_FARFISA);
		case E_RARE: return makeRareHost(E_RARE);
		case E_SCANNED: return makeScannedHost(E_SCANNED);  // (lot 2412 moteurs 3)
		case E_EIGHTY: return makeEightiesHost(E_EIGHTY);
		case E_DIGITAL: return makeDigitalHost(E_DIGITAL);
		default: return nullptr;
	}
}
inline void arrangePages(Host& h);  // (lot 7) EnvPages.hpp: the pages as CANOPEE shows them
inline std::unique_ptr<Host> makeHost(int engine) {
	std::unique_ptr<Host> h = makeBareHost(engine);
	if (h) {
		h->addEnv();  // (lot 19) before its pages: AMP ENV shows it
		arrangePages(*h);
	}
	return h;
}

}  // namespace canopee
#include "Choir.hpp"  // (SONS2 voix) the CHOIR engine, after Host

#include "AcousticHosts.hpp"  // (SONS3) the bowed strings and the winds

#include "CordesHosts.hpp"  // (SONS4 cordes) the piano, the plucked strings, the mallets

#include "Drones.hpp"  // (réanalyse 3) the free reeds, the pipes, the drones of the voice

// (2026-11-23, lot v2 moteurs) VECTOR, ADDITIVE, POLY SEM, CS-80.
#include "Vector.hpp"
#include "AddPoly.hpp"
#include "PolySem.hpp"
#include "Cs80.hpp"

// (v3 POLLEN / SOURCE) GRAINS, VOCODER, SPEAK, HARMO.
#include "Pollen.hpp"
#include "SourceHosts.hpp"

// (lot 0312, nappes) WAVE TERRAIN.
#include "Terrain.hpp"

// (lot 1412) ONDE, the wavetable synth of machines/onde.
#include "OndeHost.hpp"

// (lot 2412 moteurs) the TX81Z, the Farfisa Compact.
#include "Tx81zPoly.hpp"
#include "Farfisa.hpp"
#include "Rarities.hpp"
// (lot 2412 moteurs 3) the scanned string.
#include "ScannedPoly.hpp"
#include "Digital.hpp"
#include "Eighties.hpp"
// (lot 7) the pages as CANOPEE shows them: every envelope behind AMPLI (arrangePages).
#include "EnvPages.hpp"
