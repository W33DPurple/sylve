#pragma once
// FORÊT — the Circuit layer's sound library. Pure C++17, no Rack dependency.
//
// lib/Instruments.hpp, lib/Voices.hpp and lib/Master.hpp are copies of
// "Desktop\machines vcv\TR1000\src\dsp\", unchanged (the revision of
// 2026-10-06: Instruments.hpp 47640 bytes, 01:57:57; Voices.hpp 39813 bytes,
// 01:17:14; Master.hpp 9356 bytes, 2026-10-04 21:10:19). They hold the voices
// of the 808, the 909, the CR-78, the 606 and two synthesis voices behind one
// interface (r1000::LibVoice, r1000::Controls: TUNE, DECAY, CTRL 1, CTRL 2 and
// six more, all 0..1).
//
// Those files are a newer revision of the r1000 namespace than the copy that
// Push TR-1000 runs (src/machines/tr1000/): both live in the same plugin and in
// the same test program, so the library is read inside namespace `foretlib`
// here. The standard headers it includes are included first, at global scope:
// their include guards make the includes inside the namespace empty. Nothing
// of the copies is changed; `foretlib::r1000::LibVoice` is the library voice.
//
// After the library's 46 voices come the sixteen of the ACOUSTIC family
// (Acoustic.hpp: modal hand drums and struck or plucked instruments, on
// Plonk's objects). They wear the same InstrumentInfo (infoOf()) and the same
// Controls, so that every page, lock and alternate sound of a track reaches
// them; CircuitLayer plays whichever the track's VOICE names.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace foretlib {
#include "lib/Instruments.hpp"
}  // namespace foretlib

namespace foret {

namespace lib = foretlib::r1000;

}  // namespace foret

#include "Acoustic.hpp"
#include "SampleVoice.hpp"
#include "Variants.hpp"
#include "Perc.hpp"  // (SONS4) the PERCUSSION block, after the Basimilus
#include "bia/BiaEngine.hpp"  // (ultime) the Basimilus Iteritas Alter (copy of BASIMILUS/src/dsp, no Rack)

namespace foret {

/// The instruments of the library a track can play: every one but INST_TRACK
/// (the TR-1000's own circuits, which are not in the library), then the
/// ACOUSTIC family of Acoustic.hpp after them. The VOICE param of a track
/// holds an index into this list: instrument = index + 1; the instruments
/// from lib::kInstruments on are acoustic::Kind (instrument - kInstruments).
/// The indices are saved in patches: new voices go at the end. The last one
/// is NONE (2026-11-02): the track plays nothing, its steps stay written.
/// After NONE (2026-11-03, "plus de sons"): the voices of Variants.hpp, the
/// library's circuits with a character of their own (kVariants of them).
constexpr int kLibVoices = lib::kInstruments - 1;
constexpr int kNoneVoice = kLibVoices + acoustic::kKinds;
constexpr int kVariantFirst = kNoneVoice + 1;  // the voice of variant::kDefs[0]
constexpr int kVoices = kVariantFirst + variant::kVariants;
/// (2026-11-04) SAMPLE, after them all: the track plays a one-shot file
/// (SampleVoice.hpp; which file is the track's, Engine::sampleId). It is in
/// no list a turn walks (kVoiceOrder, FAMILY, the sounds by instrument):
/// a sample is chosen in the browser's SAMPLES view or the panel's menu; a
/// turn of VOICE on it walks the files of its family (PushForet.hpp).
/// kVoices stays the count of the circuits.
/// (ultime, 2026-11-13) SAMPLE's index is FIXED: 105, what every patch,
/// scene, lock, alternate sound and bank file of before saved for it. A voice
/// added later never goes before it (it would move SAMPLE, NONE or the
/// variants): it comes AFTER SAMPLE (kExtFirst on), and kVoices, the count of
/// the circuits before SAMPLE, stays 105. tests/test_ultime_foret.cpp reloads
/// a patch written by the code of before (tests/ultime_foret_golden.hpp).
constexpr int kSampleVoice = 105;
static_assert(kVoices == kSampleVoice, "SAMPLE stays at 105: a new voice goes after it (kExtFirst), never before");
/// The first voice after SAMPLE.
constexpr int kExtFirst = kSampleVoice + 1;
constexpr int kSampleInstrument = kSampleVoice + 1;
/// (ultime, P2) After SAMPLE: the four voices of the Basimilus Iteritas Alter
/// (Noise Engineering's drum voice, BASIMILUS/src/dsp copied into bia/: six
/// oscillators, the infinifolder, SKIN / LIQUID / METAL, three ranges), each
/// one mode and range: BIA KICK (SKIN, BASS), BIA LIQD (LIQUID, BASS: the
/// pitch falls two octaves), BIA TOM (SKIN, ALTO), BIA METL (METAL, ALTO).
/// TUNE = PITCH +-2 octaves, DECAY, CTRL 1 = HARM, CTRL 2 = FOLD, then
/// SPREAD, MORPH, ATTACK. Their instruments come after SAMPLE's.
constexpr int kExtVoices = 4;
/// Every index VOICE can hold: 0 .. kAllVoices - 1 (105 = SAMPLE).
constexpr int kAllVoices = kExtFirst + kExtVoices + perc::kKinds;  // (SONS4) + the PERCUSSION block
constexpr int kExtInstrument = kSampleInstrument + 1;
constexpr int voiceInstrument(int voice) {
	return voice < 0 ? 1 : voice == kSampleVoice ? kSampleInstrument : (voice > kSampleVoice && voice < kAllVoices) ? kExtInstrument + (voice - kExtFirst)
	     : voice > kSampleVoice ? kSampleInstrument : voice + 1;
}
constexpr bool isBia(int instrument) { return instrument >= kExtInstrument && instrument < kExtInstrument + kExtVoices; }
/// (SONS4) After the Basimilus: the PERCUSSION block (Perc.hpp), its voices
/// kPercFirst on, its instruments kPercInstrument on (voiceInstrument() maps
/// them as the Basimilus', the block following it).
constexpr int kPercFirst = kExtFirst + kExtVoices;
constexpr int kPercInstrument = kExtInstrument + kExtVoices;
constexpr bool isPerc(int instrument) { return instrument >= kPercInstrument && instrument < kPercInstrument + perc::kKinds; }
constexpr int percKind(int instrument) { return isPerc(instrument) ? instrument - kPercInstrument : 0; }
constexpr bool percVoice(int voice) { return voice >= kPercFirst && voice < kAllVoices; }
/// (lot 2412) The voices of the drum boxes, the last of the block: the box of `voice` (boites::kBoxName), -1 = none.
constexpr int kBoxVoiceFirst = kPercFirst + perc::kBoxKind;
/// (lot 2512) The percussion of the world, after the boxes.
constexpr int kWorldVoiceFirst = kPercFirst + perc::kWorldKind;
constexpr int kLateVoiceFirst = kPercFirst + perc::kLateKind;  // then the late boxes
constexpr int kVoice2512cFirst = kPercFirst + perc::ofBox(boites::kLot2512c);  // (lot 2512c) TUBES to MOTORS
constexpr int kVoice2512dFirst = kPercFirst + perc::ofBox(boites::kLot2512d);  // (lot 2512d) WATER to PALMAS
constexpr int kVoice2612First = kPercFirst + perc::ofBox(boites::kLot2612);  // (lot 2612) DISCO to SWARM
constexpr int kVoice2812First = kPercFirst + perc::ofBox(boites::kLot2812);  // (28/12) the TR-707
constexpr bool worldVoice(int voice) { return voice >= kWorldVoiceFirst && voice < kLateVoiceFirst; }
constexpr bool boxVoice(int voice) { return voice >= kPercFirst && voice < kAllVoices && perc::isBox(voice - kPercFirst); }
/// The voice as boites::Kind (a drum box's: boxVoice()), and back.
constexpr int boxKindOfVoice(int voice) { return perc::boxKind(voice - kPercFirst); }
constexpr int voiceOfBoxKind(int box) { return kPercFirst + perc::ofBox(box); }
constexpr int boxOfVoice(int voice) { return boxVoice(voice) ? boites::boxOf(boxKindOfVoice(voice)) : -1; }
/// (28/12, analog) DECAY of the 909's kick and snare has the machine's length in its middle now, three times what it
/// was: the knob that gives the length of before. The kits and the patches written before go through it.
inline float decay909(int voice, float d) {
	return voice + 1 == lib::I909_BD ? 0.42f * d : voice + 1 == lib::I909_SD ? 0.5f * d + 0.024f : d;
}
/// A voice VOICE can hold that is a circuit (not SAMPLE).
constexpr bool circuitVoice(int voice) { return voice >= 0 && voice < kAllVoices && voice != kSampleVoice; }
struct BiaDef {
	const char* name;      // eight characters
	const char* longName;
	int mode, range;       // bia::Mode, bia::Range
	int8_t sound;          // variant::Sound (= Families.hpp's fine family)
	float init[10];        // TUNE DECAY HARM FOLD SPREAD MORPH ATTACK
	float trim;            // to the level of the library's voices
};
// (r1, S4) DECAY (init) and trim measured against the voices of their family
// (tests/test_r1_racine_foret_bia.cpp): they sat 15 dB under them (RMS), a
// click more than a drum; ATTACK just right of its middle (0.75 ms rise, no noise burst): the
// hit no longer starts on a step of the output. New on 13/11: no patch holds their init.
constexpr BiaDef kBia[kExtVoices] = {
	{"BIA KICK", "BIA KICK (Basimilus, SKIN, bass)", bia::SKIN, bia::BASS, variant::V_KICK, {0.5f, 0.74f, 0.15f, 0.f, 0.f, 0.f, 0.53f, 0.5f, 0.5f, 0.5f}, 1.3f},
	{"BIA LIQD", "BIA LIQUID (Basimilus, LIQUID, bass: the pitch falls)", bia::LIQUID, bia::BASS, variant::V_KICK,
	 {0.45f, 0.74f, 0.1f, 0.f, 0.f, 0.f, 0.53f, 0.5f, 0.5f, 0.5f}, 1.3f},
	{"BIA TOM", "BIA TOM (Basimilus, SKIN, alto)", bia::SKIN, bia::ALTO, variant::V_TOM, {0.4f, 0.78f, 0.3f, 0.1f, 0.2f, 0.f, 0.53f, 0.5f, 0.5f, 0.5f}, 1.2f},
	{"BIA METL", "BIA METAL (Basimilus, METAL, alto)", bia::METAL, bia::ALTO, variant::V_METAL, {0.6f, 0.42f, 0.5f, 0.3f, 0.6f, 0.3f, 0.53f, 0.5f, 0.5f, 0.5f}, 0.68f},
};
inline const BiaDef& biaDef(int instrument) { return kBia[isBia(instrument) ? instrument - kExtInstrument : 0]; }
constexpr bool isSample(int instrument) { return instrument == kSampleInstrument; }
/// The first instrument number of the ACOUSTIC family.
constexpr int kAcousticFirst = lib::kInstruments;
/// The instrument number of acoustic voice `kind` (acoustic::Kind).
constexpr int acousticInstrument(int kind) { return kAcousticFirst + kind; }
constexpr bool isAcoustic(int instrument) { return instrument >= kAcousticFirst && instrument < kAcousticFirst + acoustic::kKinds; }
/// The instrument number of NONE: a track that plays nothing.
constexpr int kNoneInstrument = kNoneVoice + 1;
constexpr bool isNone(int instrument) { return instrument == kNoneInstrument; }
/// The voices of Variants.hpp: their instrument numbers, after NONE's.
constexpr int kVariantInstrument = kNoneInstrument + 1;
constexpr bool isVariant(int instrument) { return instrument >= kVariantInstrument && instrument < kVariantInstrument + variant::kVariants; }
constexpr int variantOf(int instrument) { return isVariant(instrument) ? instrument - kVariantInstrument : -1; }
constexpr const variant::Def& variantDef(int instrument) { return variant::kDefs[isVariant(instrument) ? instrument - kVariantInstrument : 0]; }
/// The circuit an instrument plays: its own, or a variant's.
constexpr int baseInstrument(int instrument) { return isVariant(instrument) ? variantDef(instrument).base : instrument; }
static_assert(variant::B808_BD == lib::I808_BD && variant::B808_CP == lib::I808_CP && variant::B808_MA == lib::I808_MA && variant::B808_CB == lib::I808_CB
                  && variant::B808_CY == lib::I808_CY && variant::B808_OH == lib::I808_OH && variant::B808_CH == lib::I808_CH && variant::B808_SD == lib::I808_SD,
              "the 808's numbers");
static_assert(variant::B909_BD == lib::I909_BD && variant::B909_SD == lib::I909_SD && variant::B909_LT == lib::I909_LT && variant::B909_RS == lib::I909_RS
                  && variant::B909_CP == lib::I909_CP,
              "the 909's numbers");
static_assert(variant::B78_BD == lib::I78_BD && variant::B78_SD == lib::I78_SD && variant::B78_MA == lib::I78_MA && variant::B606_CY == lib::I606_CY
                  && variant::B606_OH == lib::I606_OH && variant::B606_CH == lib::I606_CH && variant::BSYN_FM == lib::ISYN_FM && variant::BSYN_DRUM == lib::ISYN_DRUM,
              "the numbers of the CR-78, the 606 and the synthesis voices");
/// What a voice of Variants.hpp shows: its long name, the labels of its
/// circuit's free controls ("" where it fixes them), every default 0.5 (the
/// knob that gives the character), the circuit's CV reading and trim. Built
/// once (the surface's constructor asks first: SoundLibrary).
inline const lib::InstrumentInfo& variantInfo(int instrument) {
	struct Table {
		lib::InstrumentInfo info[variant::kVariants];
		Table() {
			for (int j = 0; j < variant::kVariants; j++) {
				const variant::Def& d = variant::kDefs[j];
				int b = d.base;
				const lib::InstrumentInfo& from = isAcoustic(b) ? acoustic::info(b - kAcousticFirst) : lib::instrumentInfo(b);
				lib::InstrumentInfo& i = info[j];
				i = from;
				i.name = d.longName;
				i.family = "FORET";
				for (int k = 0; k < lib::kControls; k++) {
					if (d.fixed & variant::F(k))
						i.label[k] = "";
					i.init[k] = 0.5f;
				}
			}
		}
	};
	static const Table table;
	return table.info[variantOf(instrument) < 0 ? 0 : variantOf(instrument)];
}

/// (2026-11-04) What SAMPLE shows: its six controls (SampleVoice.hpp), the
/// defaults of a sample loaded (the whole file, as recorded, 0 dB).
inline const lib::InstrumentInfo& sampleInfo() {
	// (sons2, breaks) EXTRA 3 = SLICE: a break's slice (SampleVoice.hpp), ALL at its default.
	// (lot 0312, percus) EXTRA 4 = SP-1200: the sampler's colour (SampleVoice.hpp), OFF at the middle.
	static const lib::InstrumentInfo info = {"SAMPLE", "SAMPLE", {"TUNE", "DECAY", "START", "GAIN", "VEL", "REVERSE", "SLICE", "SP-1200", "", ""},
	                                         {0.5f, 1.f, 0.f, 0.5f, 0.5f, 0.f, 0.5f, 0.5f, 0.5f, 0.5f}, 0u, 1.f};
	return info;
}

/// (ultime) What a voice of the Basimilus shows.
inline const lib::InstrumentInfo& biaInfo(int instrument) {
	struct Table {
		lib::InstrumentInfo info[kExtVoices];
		Table() {
			for (int j = 0; j < kExtVoices; j++) {
				info[j] = {kBia[j].longName, "BASIMILUS", {"TUNE", "DECAY", "HARM", "FOLD", "SPREAD", "MORPH", "ATTACK", "", "", ""}, {}, 0u, kBia[j].trim};
				for (int k = 0; k < lib::kControls; k++)
					info[j].init[k] = kBia[j].init[k];
			}
		}
	};
	static const Table table;
	return table.info[isBia(instrument) ? instrument - kExtInstrument : 0];
}

/// What an instrument shows (its names, its defaults): the library's, or the
/// acoustic voice's.
inline const lib::InstrumentInfo& infoOf(int instrument) {
	static const lib::InstrumentInfo none = {"NONE", "NONE", {"", "", "", "", "", "", "", "", "", ""},
	                                         {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f}, 0u, 0.f};
	if (isNone(instrument))
		return none;
	if (isSample(instrument))
		return sampleInfo();
	if (isBia(instrument))  // (ultime)
		return biaInfo(instrument);
	if (isPerc(instrument))  // (SONS4)
		return perc::info(percKind(instrument));
	if (isVariant(instrument))
		return variantInfo(instrument);
	return isAcoustic(instrument) ? acoustic::info(instrument - kAcousticFirst) : lib::instrumentInfo(instrument);
}

/// (lot 25) A control nobody hears while another of the voice is at 0: the time of an echo without
/// its depth, the colour of a noise that is not there. Found by playing every voice with each control
/// at two far positions and each other one at 0 (the same samples), kept by their names; `only`: the
/// one voice where it holds.
struct SilentPair {
	const char* of;
	const char* by;
	const char* only;
};
// clang-format off
inline constexpr SilentPair kSilentPairs[] = {
	{"STUT TIM", "STUT DEP", nullptr}, {"RTRG TIM", "RETRIG", nullptr}, {"SNAP LEN", "SNAP", nullptr}, {"TREM FRQ", "TREMOLO", nullptr}, {"PATTERN", "SEQ", nullptr},
	{"RATE", "MOD", nullptr}, {"SHAOS", "MOD", nullptr}, {"RATE", "WOBBLE", nullptr}, {"RATE", "DEPTH", nullptr}, {"SHAPE", "DEPTH", nullptr}, {"RUSH", "DEPTH", nullptr},
	{"N.COLOR", "NOISE", nullptr}, {"N.DECAY", "NOISE", "DRUM SYNTH"}, {"NOI FREQ", "NOISE", nullptr}, {"NOI DEC", "NOISE", nullptr}, {"NOI TONE", "NOISE", nullptr}, {"LPF", "NOISE", nullptr}, {"RESO", "NOISE", nullptr},
	{"B.TIME", "BEND", nullptr}, {"TIME", "BEND", nullptr}, {"TIME", "SWEEP", nullptr}, {"SWEEP T", "SWEEP D", nullptr}, {"RAMP DEC", "RAMP", nullptr}, {"P.TIME", "P.DEPTH", nullptr}, {"BUMP ENV", "BUMP", nullptr},
	{"MOD FREQ", "MOD", nullptr}, {"MOD DEC", "MOD", nullptr}, {"MOD FB", "MOD", nullptr}, {"TYPE", "MOD", nullptr},
	{"FM FREQ", "FM INT", nullptr}, {"FM RATE", "FM", nullptr}, {"SLOPE", "FM", nullptr}, {"RATIO", "FM", nullptr},
	{"FM TUNE", "FM AMT", nullptr}, {"FM DEC", "FM AMT", nullptr}, {"FM SWP T", "FM AMT", nullptr}, {"RATIO", "FM AMT", nullptr}, {"MODE", "FM AMT", nullptr},
	{"RATIO", "INDEX", nullptr}, {"FEEDBACK", "INDEX", nullptr}, {"I.DECAY", "INDEX", nullptr},
	{"SNR TUNE", "SNARE", nullptr}, {"SNR DEC", "SNARE", nullptr}, {"SNR MOD", "SNARE", nullptr},
	{"HOLD", "ROOM", nullptr}, {"SIZE", "ROOM", nullptr}, {"ROOM TUN", "ROOM", nullptr}, {"REV DEC", "REVERB", nullptr},
	{"SPREAD", "HARM", nullptr}, {"SPECTRA", "TIMBRE", nullptr}, {"COLOUR", "PULSE", nullptr}, {"BELL PIT", "BELL", nullptr}, {"DETUNE", "BALANCE", nullptr},
	{"KNK FRQ", "KNOCK", nullptr}, {"MID FRQ", "MID", nullptr}, {"GLIDE", "PIEP", nullptr}, {"HARMONIC", "PIEP", nullptr},
};
// clang-format on
/// The control of `in` at 0 now that keeps its control `i` from being heard, or -1. `at(k)`: control k.
template <typename At>
int silentBy(const lib::InstrumentInfo& in, int i, At at) {
	if (i < 0 || i >= lib::kControls)
		return -1;
	for (const SilentPair& p : kSilentPairs)
		if (!std::strcmp(in.label[i], p.of) && (!p.only || !std::strcmp(in.name, p.only)))
			for (int k = 0; k < lib::kControls; k++)
				if (!std::strcmp(in.label[k], p.by) && at(k) <= 0.002f)
					return k;
	return -1;
}

/// Eight characters at most, for the display and the panel, in the order of
/// lib::Instrument (from I808_BD on).
constexpr const char* kVoiceShort[kVariantFirst] = {
	"808 BD", "808 SD", "808 LT", "808 MT", "808 HT", "808 LC", "808 MC", "808 HC", "808 RS", "808 CL",
	"808 CP", "808 MA", "808 CB", "808 CY", "808 OH", "808 CH",
	"909 BD", "909 SD", "909 LT", "909 MT", "909 HT", "909 RS", "909 CP",
	"78 BD", "78 SD", "78 RS", "78 HBNG", "78 LBNG", "78 LCNG", "78 CLAV", "78 BELL", "78 MARA", "78 TAMB",
	"78 GUIRO", "78 METAL", "78 CYM", "78 HAT",
	"606 BD", "606 SD", "606 LT", "606 HT", "606 CY", "606 OH", "606 CH",
	"FM DRUM", "DRUMSYNT",
	"DRB DOUM", "DRB TEK", "DRB KA", "DJEMBE", "BENDIR", "RIQQ", "TABLA NA", "TABLA GE",
	"HANG", "BOWL", "KALIMBA", "SHAKER", "WOODBLCK", "CLAVES", "CAJON", "UDU",
	"NONE",
};
static_assert(sizeof(kVoiceShort) / sizeof(kVoiceShort[0]) == kVariantFirst, "one short name per voice of the library (the variants: their own)");

/// The same names joined for a stepped control of a Device page.
constexpr const char* kVoiceSteps =
	"808 BD|808 SD|808 LT|808 MT|808 HT|808 LC|808 MC|808 HC|808 RS|808 CL|"
	"808 CP|808 MA|808 CB|808 CY|808 OH|808 CH|"
	"909 BD|909 SD|909 LT|909 MT|909 HT|909 RS|909 CP|"
	"78 BD|78 SD|78 RS|78 HBNG|78 LBNG|78 LCNG|78 CLAV|78 BELL|78 MARA|78 TAMB|"
	"78 GUIRO|78 METAL|78 CYM|78 HAT|"
	"606 BD|606 SD|606 LT|606 HT|606 CY|606 OH|606 CH|"
	"FM DRUM|DRUMSYNT|"
	"DRB DOUM|DRB TEK|DRB KA|DJEMBE|BENDIR|RIQQ|TABLA NA|TABLA GE|"
	"HANG|BOWL|KALIMBA|SHAKER|WOODBLCK|CLAVES|CAJON|UDU|NONE"
	// (2026-11-03) the voices of Variants.hpp, in their order.
	"|PSY KICK|PSY LONG|FOREST K|RUMBLE K|TEKPUNCH|DUB KICK|FM KICK|HARDKICK|LOFI K|CLICK K|SUB 808|SUB SINE|TIGHT CH"
	"|METAL CH|DARK CH|NOISE CH|FM HAT|TICK CH|DARK OH|SIZZ OH|METAL OH|NOISE OH|PSY OH|PSY SNR|DUB SNR|SYN SNR"
	"|LOFI SN|BIG CLAP|TIGHT CP|DARK CP|PSY TOM|DEEP TOM|FM TOM|RIDE|FM RIDE|DARK CYM|TIGHT SH|SOFT SH|PSY RIM"
	"|FM WOOD|DUB BELL|PSY ZAP"
	// (2026-11-04) SAMPLE, after them all.
	"|SAMPLE"
	// (ultime) the Basimilus, after SAMPLE.
	"|BIA KICK|BIA LIQD|BIA TOM|BIA METL"
	// (SONS4) the PERCUSSION block (Perc.hpp), after the Basimilus.
	"|AC HAT C|AC HAT O|AC PEDAL|AC RIDE|RIDE BEL|AC CRASH|SPLASH|CHINA|909 CH|909 OH"
	"|909 RIDE|909 CRSH|AC KICK|AC SNARE|XSTICK|AC TOM H|AC TOM M|AC FLOOR|BRUSH|TIMPANI"
	"|CONC BD|TRIANGLE|GONG|TAMTAM|TAIKO|TIMBALE|AGOGO|CUICA|SURDO|PANDEIRO"
	"|CABASA|CASTANET|CONGA AC|BONGO AC|TALKING|SHEKERE|DHOL|MRIDANGM|CHIMES|SIMMONS"
	// (reana3) the second block (Perc2Defs.hpp), after the first.
	"|DHOLAK|DAF|TAR|VIBRASLP|WHISTLE|HARDTAIL|SCRATCH"
	// (v2 moteurs) the third block (Perc3Defs.hpp), after the second.
	"|DFAM|MBASE 11|SDS-V|SYNCUSS|BLIP|ZAP"
	// (lot 0312, percus) the fourth block (PercSdsDefs.hpp), after the third.
	"|SDS KICK|SDS SNR"
	// (lot 0312, petits) the fifth block (PercPetitsDefs.hpp), after the fourth.
	"|BYTEBEAT|MORSING"
	// (lot 2412) the drum boxes (boites/Boites.hpp), after the fifth.
#define FORET_BOX_STEP(id, court, son, hz, demi, niveau, noms, init, titre) "|" court
	BOITES_2412(FORET_BOX_STEP)
	// (lot 2512) the percussion of the world (monde/Liste.hpp), after the boxes.
#define FORET_WORLD_STEP(id, court, son, loi, hz, demi, noms, init, titre) "|" court
	MONDE(FORET_WORLD_STEP)
#undef FORET_WORLD_STEP
	BOITES_2512(FORET_BOX_STEP);
#undef FORET_BOX_STEP

/// The families of the list, in its order, and where each starts (an index of
/// a voice): Shift + an encoder of KIT jumps from one to the next.
constexpr int kFamilies = 7;
constexpr int kFamilyFirst[kFamilies] = {0, lib::I909_BD - 1, lib::I78_BD - 1, lib::I606_BD - 1, lib::ISYN_FM - 1, kLibVoices, kNoneVoice};
constexpr const char* kFamilyName[kFamilies] = {"TR-808", "TR-909", "CR-78", "TR-606", "SYNTH", "ACOUSTIC", "NONE"};
/// The family of a voice (an index of kFamilyFirst); a variant: its circuit's.
inline int familyOf(int voice) {
	if (voice == kSampleVoice)
		return kFamilies - 1;  // SAMPLE: no machine (as NONE)
	if (percVoice(voice)) {  // (SONS4) the 909's to the TR-909, the Simmons to SYNTH, the others ACOUSTIC
		int k = voice - kPercFirst;
		if (perc::isWorld(k))
			return 5;  // (lot 2512) ACOUSTIC
		return k >= perc::H909_CH && k <= perc::H909_CRASH ? 1 : (k == perc::SIMMONS || k == perc::HARDTAIL || k == perc::SCRATCH || k >= perc::DFAM) ? 4 : 5;  // (reana3) the hard tail and the scratch: SYNTH; (v2 moteurs) the third block too
	}
	if (voice > kSampleVoice && voice < kAllVoices)
		return 4;  // (ultime) the Basimilus: SYNTH
	if (voice >= kVariantFirst && voice < kVoices)
		voice = variant::kDefs[voice - kVariantFirst].base - 1;
	int f = 0;
	for (int i = 0; i < kFamilies; i++)
		if (voice >= kFamilyFirst[i])
			f = i;
	return f;
}
/// Shift + a turn of a VOICE of KIT: the first voice of the next family
/// (`dir` > 0) or of this one, then the one before (`dir` < 0). Stops at the ends.
inline int familyJump(int voice, int dir) {
	int f = familyOf(voice);
	if (dir > 0)
		return f + 1 < kFamilies ? kFamilyFirst[f + 1] : voice;
	if (voice > kFamilyFirst[f])
		return kFamilyFirst[f];
	return f > 0 ? kFamilyFirst[f - 1] : voice;
}

inline const char* voiceShort(int voice) {
	if (voice == kSampleVoice)
		return "SAMPLE";
	if (percVoice(voice))  // (SONS4)
		return perc::kShort[voice - kPercFirst];
	if (voice > kSampleVoice && voice < kAllVoices)  // (ultime)
		return kBia[voice - kExtFirst].name;
	voice = voice < 0 ? 0 : (voice >= kVoices ? kVoices - 1 : voice);
	return voice >= kVariantFirst ? variant::kDefs[voice - kVariantFirst].name : kVoiceShort[voice];
}

/// A closed hat chokes the open hats of the other tracks, as on the machines
/// (a variant: what it says it is).
inline bool isClosedHat(int instrument) {
	if (isPerc(instrument))  // (SONS4)
		return perc::closedHat(percKind(instrument));
	if (isVariant(instrument))
		return variantDef(instrument).hat == variant::H_CLOSED;
	return instrument == lib::I808_CH || instrument == lib::I606_CH || instrument == lib::I78_HH;
}
inline bool isOpenHat(int instrument) {
	if (isPerc(instrument))  // (SONS4)
		return perc::openHat(percKind(instrument));
	if (isVariant(instrument))
		return variantDef(instrument).hat == variant::H_OPEN;
	return instrument == lib::I808_OH || instrument == lib::I606_OH;
}

/// What a voice of Variants.hpp does after its circuit: the filters, the
/// gate, the drive, the gain. One for the library voice of a track, one for
/// its acoustic voice: each rings out with the character it was struck with.
/// `def` < 0: nothing (the circuit as it comes, the sample untouched).
struct VariantShape {
	int def = -1;          // an index of variant::kDefs, -1 = none
	lib::Svf hp, lp;
	float env = 1.f, srAt = 0.f, gHp = 0.f, gLp = 0.f, fall = 1.f, chokeFall = 1.f, knobAt = 0.5f;
	bool choked = false;

	void strike(int d) {
		if (d != def)
			srAt = 0.f;  // the coefficients again
		def = d;
		env = 1.f;
		choked = false;
	}
	void off() { def = -1; }
	/// `knob`: the track's DECAY; the gate follows it, a quarter to four times its time (28/12: under a gate shorter
	/// than the circuit DECAY did next to nothing), its own in the middle.
	float step(float y, float sampleRate, float knob = -1.f) {
		const variant::Def& d = variant::kDefs[def];
		if (knob < 0.f)
			knob = knobAt;  // it rings out under another voice: with what it had
		if (srAt != sampleRate || (d.gate > 0.f && knob != knobAt)) {
			srAt = sampleRate;
			knobAt = knob;
			gHp = d.hp > 0.f ? lib::svfG(d.hp, sampleRate) : 0.f;
			gLp = d.lp > 0.f ? lib::svfG(d.lp, sampleRate) : 0.f;
			fall = d.gate > 0.f ? std::exp(-1.f / (d.gate * lib::expo(0.25f, 4.f, knob) * sampleRate)) : 1.f;
			chokeFall = std::exp(-1.f / (0.003f * sampleRate));
		}
		if (d.drive > 0.f)
			y = lib::fastTanh((1.f + d.drive) * y) / lib::fastTanh(1.f + d.drive);
		if (gHp > 0.f) {
			hp.step(y, gHp, 1.414f);
			y = hp.high;
		}
		if (gLp > 0.f) {
			lp.step(y, gLp, 1.414f);
			y = lp.low;
		}
		if (choked)
			env *= chokeFall;
		else if (d.gate > 0.f)
			env *= fall;
		return d.gain * env * y;
	}
};

/// The Circuit layer of a track: one voice of the library, struck and played as
/// the library plays it. It is the library voice itself, nothing added: the
/// level, the pan and (later) the effects come after it, in the track.
/// An ACOUSTIC instrument is played by the acoustic voice beside it; the
/// other one rings out with the controls it last had (the library voice
/// until it is silent), so a track that changes family does not click. A
/// track that never plays an acoustic voice is the library voice alone,
/// sample for sample.
/// A voice of Variants.hpp (2026-11-03) is its circuit's voice (library or
/// acoustic) played with the variant's controls and shaped after (VariantShape);
/// a track that never plays one is what it was, sample for sample.
/// SAMPLE (2026-11-04) is played by the sample voice beside them
/// (SampleVoice.hpp, the file Engine::sound() hands over in nextSample); the
/// circuits ring out under it with the controls they last had, and the
/// sample rings out under a circuit struck after it. A track that never
/// plays a sample is what it was, sample for sample.
struct CircuitLayer {
	lib::LibVoice voice;
	acoustic::Voice acousticVoice;
	bool acousticOn = false;   // the track's instrument is the acoustic voice
	bool libTail = false;      // the library voice still rings under it
	VariantShape libShape, acousticShape;
	/// (mot5 son) The shape of the voice that waits for the end of the 3 ms fade of the one it cuts
	/// (-2: none waits): put on at once, the old voice jumped to the gain and the drive of the new one.
	int libWaits = -2, acousticWaits = -2;
	SampleVoice sampleVoice;   // (2026-11-04) SAMPLE
	bool sampleOn = false;     // the track's instrument is SAMPLE
	// (ultime) The Basimilus: its voice, which of the four, a strike waiting for
	// its controls (the trigger reads HARM, ATTACK and the mode), its velocity.
	bia::Engine biaVoice;
	bool biaOn = false, biaTrig = false;
	int biaKind = 0;
	float biaVel = 0.f;
	float metlAt = 0.42f, metlGain = 1.f;  // (v10) BIA METL's level by its DECAY
	lib::Controls biaLast;  // (r2) the controls the Basimilus last played as the track's voice
	// (relecture) The instrument struck last, and whether the track has another voice since (the
	// engine says so when the value of VOICE it read last, `voiceAt`, changes).
	int struck = -1;
	bool left = false;
	float voiceAt = -1.f;
	const SampleData* nextSample = nullptr;  // what a strike of SAMPLE plays (null: silent)
	// (SONS4) The PERCUSSION block: its voice, and whether it is the track's.
	perc::Voice percVoice;
	bool percOn = false;

	/// (an2212 moteurs) A tonal voice struck again while it rings: its phase or its level
	/// law starts again and the ring was cut in one sample (808 BD 3.7 V, FM KICK 3.8 V,
	/// BIA LIQD 2.6 V: a click over the kick's own). The jump is added back and let go over
	/// 1.5 ms. The noises (no pitch to cut) and the 909, whose oscillators do start
	/// again at the trigger, are left as they are.
	bool again = false;
	float seam = 0.f, seamK = 0.f, was = 0.f;
	int seamHold = 0;  // (lot 25) the Basimilus starts again two samples after its trigger: the ring is held until then
	float seamFrom = 0.f;
	static bool ringsTonal(int instrument) {
		if (isPerc(instrument)) {
			const int k = percKind(instrument);
			return k == perc::SIMMONS || k == perc::HARDTAIL || k == perc::WHISTLE || k == perc::SCRATCH;
		}
		if (isBia(instrument))
			return true;
		const int k = isSample(instrument) ? -1 : baseInstrument(instrument);
		return k == lib::I808_BD || k == lib::I606_LT || k == lib::I606_HT || k == lib::ISYN_FM || k == lib::ISYN_DRUM;
	}
	void strike(int instrument, float velocity, const acoustic::Key& key = acoustic::Key()) {
		again = std::fabs(was) > 0.01f && ringsTonal(instrument) && instrument == this->instrument();
		seamHold = 0;
		struck = instrument;
		left = false;
		voiceAt = -1.f;
		percOn = isPerc(instrument);  // (SONS4) the others ring out under it
		if (percOn) {
			sampleOn = biaOn = false;
			percVoice.strike(percKind(instrument), velocity, key);
			return;
		}
		if (isSample(instrument)) {
			sampleOn = true;
			biaOn = false;
			sampleVoice.strike(nextSample, velocity);
			return;
		}
		sampleOn = false;
		if (isBia(instrument)) {  // (ultime) the circuits and a sample ring out under it
			biaOn = biaTrig = true;
			biaKind = instrument - kExtInstrument;
			biaVel = velocity;
			return;
		}
		biaOn = false;
		int v = variantOf(instrument);
		instrument = baseInstrument(instrument);
		if (isAcoustic(instrument)) {
			if (!acousticOn)
				libTail = voice.kind != lib::INST_TRACK;
			acousticOn = true;
			acousticVoice.strike(instrument - kAcousticFirst, velocity, key);
			if (acousticVoice.swapping())
				acousticWaits = v;
			else
				wear(acousticShape, acousticWaits, v);
			return;
		}
		acousticOn = false;
		voice.strike(instrument, velocity);
		if (voice.fading)
			libWaits = v;
		else
			wear(libShape, libWaits, v);
	}
	static void wear(VariantShape& shape, int& waits, int v) {
		waits = -2;
		if (v >= 0)
			shape.strike(v);
		else
			shape.off();
	}
	void choke() {
		if (percOn) {  // (SONS4)
			percVoice.choke();
			return;
		}
		if (biaOn)
			return;  // (ultime) the Basimilus is no hat
		if (sampleOn) {
			sampleVoice.choke();
			return;
		}
		if (acousticOn)
			return;
		if (libShape.def >= 0 && variant::kDefs[libShape.def].hat == variant::H_OPEN)
			libShape.choked = true;
		voice.choke();
	}
	/// An open hat the AUTO choke closes: an open hat of the library, or a
	/// sample of the OH family (2026-11-04).
	bool openHat() const {
		if (percOn)  // (SONS4)
			return percVoice.active && perc::openHat(percVoice.kind);
		if (biaOn)
			return false;
		if (sampleOn)
			return sampleVoice.active && sampleVoice.src && sampleVoice.src->hat == variant::H_OPEN;
		return isOpenHat(instrument());
	}
	int instrument() const {
		if (percOn)  // (SONS4)
			return kPercInstrument + (percVoice.kind < 0 ? 0 : percVoice.kind);
		if (sampleOn)
			return kSampleInstrument;
		if (biaOn)
			return kExtInstrument + biaKind;
		if (acousticOn && acousticWaits >= 0)
			return kVariantInstrument + acousticWaits;
		if (!acousticOn && libWaits >= 0)
			return kVariantInstrument + libWaits;
		if (acousticOn)
			return acousticShape.def >= 0 ? kVariantInstrument + acousticShape.def : kAcousticFirst + acousticVoice.kind;
		return libShape.def >= 0 ? kVariantInstrument + libShape.def : voice.kind;
	}
	/// One sample, the library's trim included.
	float step(const lib::Controls& c, float sampleRate) {
		float y = layers(c, sampleRate);
		if (again) {  // (an2212 moteurs)
			again = false;
			seamK = std::exp(-1.f / (0.0015f * sampleRate));
			seam = was - y;
			seamHold = percOn || sampleOn || !biaOn ? 0 : 3;
			seamFrom = was;
		}
		else if (seamHold > 0) {
			seamHold--;
			seam = seamFrom - y;
		}
		if (seam != 0.f) {
			y += seam;
			seam = std::fabs(seam) > 1e-6f ? seam * seamK : 0.f;
		}
		was = y;
		return y;
	}
	float layers(const lib::Controls& c, float sampleRate) {
		if (libWaits != -2 && !voice.fading)
			wear(libShape, libWaits, libWaits);
		if (acousticWaits != -2 && !acousticVoice.swapping())
			wear(acousticShape, acousticWaits, acousticWaits);
		if (!sampleOn && !sampleVoice.active && !biaOn && !biaTrig && !biaVoice.active && !percOn && !percVoice.active)
			return circuits(c, sampleRate);
		float y = sampleOn || biaOn || percOn ? tails(c, sampleRate) : circuits(c, sampleRate);
		if (percVoice.active)  // (SONS4)
			y += percVoice.step(c, sampleRate, percOn && !left);
		if (sampleVoice.active) {
			if (sampleOn && !left)
				sampleVoice.timeScale = c.timeScale;  // (lot1512 liste, 17) SYNC STRETCH
			y += sampleVoice.step(c.tune, c.decay, c.c1, c.c2, c.x[0], c.x[1], c.pitch, sampleRate, sampleOn && !left, c.x[2], c.x[3]);  // (sons2, breaks) SLICE; (lot 0312, percus) SP-1200
		}
		if (biaTrig || biaVoice.active)
			y += biaStep(c, sampleRate);
		return y;
	}
	/// (ultime) The Basimilus, one sample, in the library's units (+-1 at full
	/// velocity): TUNE = PITCH +-2 octaves (1 V/oct on top), DECAY, CTRL 1 HARM,
	/// CTRL 2 FOLD, SPREAD, MORPH, ATTACK. A voice left rings with the controls
	/// of the track as they are (its own tail).
	float biaStep(const lib::Controls& in, float sampleRate) {
		const BiaDef& d = kBia[biaKind < 0 || biaKind >= kExtVoices ? 0 : biaKind];
		// (r2) Once the track is another voice (its VOICE turned, or another
		// instrument struck), the Basimilus rings out with the controls it last
		// had as itself: the new voice's TUNE / DECAY / CTRL no longer jump its
		// tail (son.md S7: BIA TOM > 808 BD jumped 2.55 V).
		if ((biaOn && !left) || biaTrig)
			biaLast = in;
		const lib::Controls& c = biaLast;
		bia::Controls b;
		b.pitch = (c.tune - 0.5f) * 4.f + c.pitch;
		b.decay = c.decay;
		b.harm = c.c1;
		b.fold = c.c2;
		b.spread = c.x[0];
		b.morph = c.x[1];
		b.attack = c.x[2];
		float level = 1.f;
		if (biaKind == 3) {
			// (v10) BIA METL: its DECAY moved it by -14 / +15 LU (half comes back,
			// 0 at its default), the top of ATTACK rose slower than the sound
			// falls (-31 LU: silence): the end of its travel is gentler.
			if (b.decay != metlAt) {
				metlAt = b.decay;
				float x = b.decay < 0.42f ? (b.decay - 0.42f) / 0.42f : (b.decay - 0.42f) / 0.58f;
				metlGain = std::pow(10.f, -0.5f * x * std::fabs(x));
			}
			level = metlGain;
			if (b.attack > 0.7f)
				b.attack = 0.7f + 0.2f * (b.attack - 0.7f);  // (pass 2) 0.4: -9.8 LU at the top
		}
		b.mode = d.mode;
		b.range = d.range;
		if (biaTrig) {
			biaVoice.trigger(b);
			biaTrig = false;
		}
		return biaVoice.process(b, static_cast<double>(sampleRate)) * (level * biaVel * d.trim / bia::kOutVolts);
	}

private:
	/// The circuits while SAMPLE plays: they ring out with what they last had.
	float tails(const lib::Controls& c, float sampleRate) {
		float y = 0.f;
		if (voice.kind != lib::INST_TRACK) {
			float t = voice.step(c, sampleRate, false);
			y += libShape.def >= 0 ? libShape.step(t, sampleRate) : t;
		}
		if (acousticVoice.active) {
			float a = acousticVoice.step(c, sampleRate, false);
			y += acousticShape.def >= 0 ? acousticShape.step(a, sampleRate) : a;
		}
		return y;
	}
	/// The circuits (the layer as it was before SAMPLE).
	float circuits(const lib::Controls& c, float sampleRate) {
		if (libShape.def < 0 && acousticShape.def < 0)
			return plain(c, sampleRate);
		lib::Controls m = c;
		if (!acousticOn) {
			if (libShape.def >= 0)
				m = variant::mapped(c, variant::kDefs[libShape.def]);
			float y = voice.step(m, sampleRate, !left);
			if (libShape.def >= 0)
				y = libShape.step(y, sampleRate, left ? -1.f : c.decay);
			if (acousticVoice.active) {
				float a = acousticVoice.step(c, sampleRate, false);
				y += acousticShape.def >= 0 ? acousticShape.step(a, sampleRate) : a;
			}
			return y;
		}
		if (acousticShape.def >= 0)
			m = variant::mapped(c, variant::kDefs[acousticShape.def]);
		float y = acousticVoice.step(m, sampleRate, !left);
		if (acousticShape.def >= 0)
			y = acousticShape.step(y, sampleRate, left ? -1.f : c.decay);
		if (libTail) {
			float t = voice.step(c, sampleRate, false);
			libTail = voice.recent > 1e-4f;
			y += libShape.def >= 0 ? libShape.step(t, sampleRate) : t;
		}
		return y;
	}

	/// The layer as it was before the variants (no variant anywhere).
	float plain(const lib::Controls& c, float sampleRate) {
		if (!acousticOn) {
			float y = voice.step(c, sampleRate, !left);
			if (acousticVoice.active)
				y += acousticVoice.step(c, sampleRate, false);
			return y;
		}
		float y = acousticVoice.step(c, sampleRate, !left);
		if (libTail) {
			y += voice.step(c, sampleRate, false);
			libTail = voice.recent > 1e-4f;
		}
		return y;
	}
};

}  // namespace foret
