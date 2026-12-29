#pragma once
// FORÊT — the kits, the sounds of a track and the bank sorted by family
// (2026-11-03). Pure C++17, no Rack dependency (tests/test_foret_families.cpp).
//
// Nothing here is renumbered: a kit is still the index of factoryKit(), a
// voice the index VOICE holds (Library.hpp), what patches and bank files save.
// These are tables of display order on top of them.
//
//   KITS     eight families by genre or character, each kit in exactly one,
//            the most useful first in each. Browse shows a family a page:
//            scene buttons 1-8 = the eight families with their pattern,
//            Shift + 1-8 = the same, the sound alone (pages 9-16); the
//            places a family leaves empty on its page are gaps the list
//            skips (core::BrowseHost::browseGap).
//   VOICES   nine families by instrument (KICK, SNARE/CLAP, HATS, TOMS,
//            PERC, HAND DRUM, TONAL, SYNTH, NONE), in a display order that
//            a turn of VOICE walks: from a hat the next voices are hats.
//            Shift + a turn of VOICE (Device > KIT) = the first voice of the
//            next family. The families of machines of Library.hpp (TR-808,
//            TR-909...) stay as they are; they are no longer what Shift
//            jumps by.
//   BANK     a bank file of a kit carries the family of the kit it came from
//            ("family" by name, changeable); a file written before has none
//            and falls into the family of the factory kit it is nearest to
//            (five tracks or more on the same voices), else USER. A pattern
//            saved alone is PATTERN.
//   SOUNDS   (2026-11-03) twenty fine families of a track's sound, by
//            instrument (KICK, CLAP, SNARE, CH, OH, CYMBAL, TOM, CONGA, RIM,
//            CLAVE, COWBELL, WOOD, SHAKER, TAMB, METAL, HANDDRUM, TONAL, BASS,
//            SYNTH/FX, NONE), each inside one of the nine above; what a sound
//            is comes from its track's name, then its voice (soundFamilyOf).
//            The VOICE turn walks them in order. A track's sound saved alone
//            in the bank has the tag soundTag(family), after the kits'.
//            Sounds.hpp is the library of the sounds on them.
#include "Kits.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

namespace foret {

// --- the kits -----------------------------------------------------------------------------
constexpr int kKitFamilies = 15;
// (v2 styles rythme) The eighth family, INIT's alone before, is HARD/PSY: the
// kits of the hard and psy styles of GEN's third page, INIT last (a bank file
// that says "INIT" still falls there: bankFamilyByName).
constexpr const char* kKitFamilyName[kKitFamilies] = {"FOREST PSY", "PSY CHILL", "ACOUSTIC", "TECHNO",
                                                       "HOUSE", "BREAKS/DNB", "HIPHOP/LOFI", "HARD/PSY", "MACHINES", "MACHINES 2", "WORLD", "MACHINES 3", "MACHINES 4", "MATTER", "MATTER/707"};
constexpr int kKitHardPsy = 7;
/// The kits of each family, the most useful first; -1 = an empty place of its page.
constexpr int kKitFamilyKits[kKitFamilies][8] = {
	{0, 19, 2, 20, 7, 6, 4, -1},      // FOREST MIXTE NIGHT TRANCE TRIBAL GLITCH MICRO
	{1, 5, 13, 36, 38, 49, 53, -1},   // PSYCHILL DUB AMBIENT; (SONS4) WORLD; (reana3) BAZAAR; (v2 styles rythme) DOWNTMPO; (lot 0312, percus) DRUMSYN (FOREST PSY's page is full)
	{17, 18, 16, 3, 32, 34, 35, -1},  // HANDPAN RITUEL ORIENT ORGANIC; (SONS4) ACOUSTIC LATIN ORCHSTRA
	{8, 14, 11, 22, 21, 37, 41, -1},  // TECHNO MINIMAL DUBTECH ACID HARDTECH; (reana3) HARDSTYL; (v2 moteurs) FREETEK
	{9, 24, 23, 27, 39, 54, 55, -1},  // HOUSE AFRO DISCO GARAGE; (reana3) BATUCADA; (lot 0812D mental) MENTAL ACIDCORE (the only page with room: HARD/PSY's is full)
	{26, 10, 25, 12, 42, 15, 51, -1}, // BREAKS DNB JUNGLE ELECTRO; (v2 moteurs) DFAM (beside ELECTRO: the TECHNO page is full); (v6) INDUS moved to HARD/PSY, INIT here (off the hard page); (v9 gen browse) DUBSTEP after INIT (INIT keeps its place)
	{30, 31, 28, 29, 33, 40, 52, -1}, // BOOMBAP LOFI TRAP DEMBOW; (SONS4) JAZZ; (reana3) TURNTBL; (lot 0312, percus) SIMMONS (electro, beside ELECTRO's hip-hop: BREAKS/DNB's page is full)
	{43, 44, 45, 46, 47, 48, 50, -1}, // (v2 styles rythme) TRIBE GABBER RUMBLE FULLON DARKPSY HITECH; (v6) INDUS beside them (INIT: BREAKS/DNB's last)
	{56, 57, 58, 59, 60, 61, 62, -1}, // (lot 2412) the drum boxes, one kit each: VERMONA MINIPOPS ER-1 DR-110 PULSAR23 KPR-77 TECHSTAR
	{63, 64, 65, 66, 67, kKitXbase, kKitPerkons, -1}, // MACHDRUM RYTM NORDDRUM VOLCA K, VOLCA B; (lot 2512) XBASE PERKONS
	{kMondeKitFirst, kMondeKitFirst + 1, kMondeKitFirst + 2, kMondeKitFirst + 3, kMondeKitFirst + 4, kMondeKitFirst + 5, kMondeKitFirst + 6, -1}, // (lot 2512) INDIA AFRICA DESERT CAPOEIRA CARIBE TAIKO BRUSHES
	{kKitDmx, kKitPlumbutt, kKitHardcore, kKitDiscoBox, kKitLarsen, kKitGated, kKitSwarm, -1}, // (lot 2512) DMX PLUMBUTT HARDCORE; (lot 2612) DISCO BX LARSEN GATED SWARM
	{kKitTubes, kKitBent, kKitMouth, kKitVactrol, kKitMesh, kKitMotors, kKitPhone, -1}, // (lot 2512c) the boxes no one sells; (lot 2512d) PHONE beside MOTORS
	{kKitWater, kKitGlass, kKitPaper, kKitWires, kKitRadio, kKitFauna, kKitPalmas, -1}, // (lot 2512d) matters and places
	{kKitPrepared, kKitScrap, kKitTr707, -1, -1, -1, -1, -1}, // (lot 2612) a prepared piano, a breaker's yard; (28/12) the TR-707, the only page with room
};
/// The family of factory kit `kit`, -1 = none (out of range).
inline int kitFamilyOf(int kit) {
	for (int f = 0; f < kKitFamilies; f++)
		for (int i = 0; i < 8; i++)
			if (kKitFamilyKits[f][i] >= 0 && kKitFamilyKits[f][i] == kit)
				return f;
	return -1;
}

// Browse: a page a family, eight places a page; the first eight pages with the
// pattern, the next eight the sound alone.
constexpr int kKitSlots = 2 * kKitFamilies * 8;
// (lot 2412) The ninth to fifteenth families (MACHINES, MACHINES 2, WORLD, MACHINES 3, MACHINES 4, MATTER, MATTER/707) come after those sixteen pages, which
// keep their scene buttons: pages 17, 19, 21, 23, 25, 27 and 29 with the pattern, 18, 20, 22, 24, 26, 28 and 30 the sound alone.
constexpr int kKitScened = 8;  // the families of the sixteen first pages
/// The family of page `page` (a page = eight places), and whether it brings the pattern.
constexpr int kitPageFamily(int page) { return page < 2 * kKitScened ? page % kKitScened : kKitScened + (page - 2 * kKitScened) / 2; }
constexpr bool kitPageWithPattern(int page) { return page < 2 * kKitScened ? page < kKitScened : (page - 2 * kKitScened) % 2 == 0; }
constexpr int kitPageOf(int family, bool withPattern) {
	return family < kKitScened ? family + (withPattern ? 0 : kKitScened) : 2 * kKitScened + 2 * (family - kKitScened) + (withPattern ? 0 : 1);
}
/// The same page the other way (with its pattern / the sound alone).
constexpr int kitPageOther(int page) { return kitPageOf(kitPageFamily(page), !kitPageWithPattern(page)); }
/// The kit at place `slot` of Browse, -1 = a gap.
inline int kitOfSlot(int slot) {
	if (slot < 0 || slot >= kKitSlots)
		return -1;
	return kKitFamilyKits[kitPageFamily(slot / 8)][slot % 8];
}
inline bool slotWithPattern(int slot) { return kitPageWithPattern(slot / 8); }
/// The place of kit `kit` in Browse (with its pattern, or the sound alone), -1 = none.
inline int slotOfKit(int kit, bool withPattern) {
	for (int f = 0; f < kKitFamilies; f++)
		for (int i = 0; i < 8; i++)
			if (kKitFamilyKits[f][i] == kit && kit >= 0)
				return kitPageOf(f, withPattern) * 8 + i;
	return -1;
}
// (ultime, 2026-11-13) "? DICE": the last place of every page of Browse,
// where no family has a kit (each leaves its eighth place empty): a press
// draws one of the kits of that page's family, with the page's way (with its
// pattern or the sound alone). No place moves; nothing is saved by place.
/// Place `slot` of Browse is the page's DICE.
inline bool kitDicePlace(int slot) {
	if (slot < 0 || slot >= kKitSlots || slot % 8 != 7)
		return false;
	return kitOfSlot(slot) < 0;
}
static_assert(kKitFamilyKits[0][7] < 0 && kKitFamilyKits[1][7] < 0 && kKitFamilyKits[2][7] < 0 && kKitFamilyKits[3][7] < 0 && kKitFamilyKits[4][7] < 0
                  && kKitFamilyKits[5][7] < 0 && kKitFamilyKits[6][7] < 0 && kKitFamilyKits[7][7] < 0 && kKitFamilyKits[8][7] < 0 && kKitFamilyKits[9][7] < 0 && kKitFamilyKits[10][7] < 0 && kKitFamilyKits[11][7] < 0 && kKitFamilyKits[12][7] < 0 && kKitFamilyKits[13][7] < 0 && kKitFamilyKits[14][7] < 0,
              "the eighth place of every family is free: the page's DICE");
/// The kit the DICE of place `slot` draws with the die `r` (any 32 bits), -1 = none.
inline int kitDice(int slot, uint32_t r) {
	if (!kitDicePlace(slot))
		return -1;
	int fam = kitPageFamily(slot / 8), n = 0;
	for (int i = 0; i < 8; i++)
		n += kKitFamilyKits[fam][i] >= 0;
	if (!n)
		return -1;
	int want = static_cast<int>(r % static_cast<uint32_t>(n));
	for (int i = 0; i < 8; i++)
		if (kKitFamilyKits[fam][i] >= 0 && want-- == 0)
			return kKitFamilyKits[fam][i];
	return -1;
}
/// The name of page `page` of Browse: its family ("FOREST PSY", "FOREST PSY snd").
inline void kitPageName(int page, char* out, size_t size) {
	if (!size)
		return;
	if (page < 0 || page >= 2 * kKitFamilies) {
		out[0] = 0;
		return;
	}
	std::snprintf(out, size, "%s%s", kKitFamilyName[kitPageFamily(page)], kitPageWithPattern(page) ? "" : " snd");
}

// --- the voices of a track ------------------------------------------------------------------
// Primary generator only. A simulated ROM (707, DMX, E12, XBase hats) computes
// its words, it does not play recorded audio. Variants follow their base.
// Saved VOICE order, independent of the display order and optional layers.
enum class VoiceNature : uint8_t { Analog, Synth, Sample, Empty };
constexpr VoiceNature voiceNature(int voice) {
	using N = VoiceNature;
	constexpr N Analog = N::Analog, Synth = N::Synth, Sample = N::Sample, Empty = N::Empty;
	constexpr N entries[] = {
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 0 lib/Voices (808 BD .. 808 MA)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 12 lib/Voices (808 CB .. 78 BD)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 24 lib/Voices (78 SD .. 78 CYM)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Synth, Synth,  // 36 lib/Voices (78 HAT .. DRUMSYNT)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 46 Acoustic (DRB DOUM .. SHAKER)
		Synth, Synth, Synth, Synth,  // 58 Acoustic (WOODBLCK .. UDU)
		Empty,  // 62 NONE (NONE .. NONE)
		Synth, Synth, Analog, Analog, Analog, Analog, Synth, Synth, Analog, Synth, Analog, Synth,  // 63 Variants (PSY KICK .. SUB SINE)
		Analog, Analog, Analog, Synth, Synth, Analog, Analog, Analog, Analog, Synth, Analog, Analog,  // 75 Variants (TIGHT CH .. PSY SNR)
		Analog, Synth, Analog, Analog, Analog, Analog, Synth, Analog, Synth, Analog, Synth, Analog,  // 87 Variants (DUB SNR .. DARK CYM)
		Analog, Analog, Analog, Synth, Analog, Synth,  // 99 Variants (TIGHT SH .. PSY ZAP)
		Sample,  // 105 SampleVoice (SAMPLE .. SAMPLE)
		Synth, Synth, Synth, Synth,  // 106 bia (BIA KICK .. BIA METL)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 110 Perc (AC HAT C .. 909 CRSH)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 122 Perc (AC KICK .. TAMTAM)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 134 Perc (TAIKO .. SHEKERE)
		Synth, Synth, Synth, Analog,  // 146 Perc (DHOL .. SIMMONS)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 150 Perc2 (DHOLAK .. SCRATCH)
		Analog, Analog, Analog, Analog, Synth, Synth,  // 157 Perc3 (DFAM .. ZAP)
		Analog, Analog,  // 163 PercSds (SDS KICK .. SDS SNR)
		Synth, Synth,  // 165 PercPetits (BYTEBEAT .. MORSING)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 167 boites/Vermona (DRM KICK .. DRM OH)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 175 boites/MiniPops (MP KICK .. MP RIM)
		Analog,  // 187 boites/MiniPops (MP COWB .. MP COWB)
		Synth, Synth, Synth, Synth, Synth, Synth,  // 188 boites/Er1 (ER KICK .. ER RING)
		Analog, Analog, Analog, Analog, Analog, Analog,  // 194 boites/Dr110 (110 BD .. 110 CP)
		Analog, Synth, Analog, Analog, Analog, Analog,  // 200 boites/Pulsar23 (P23 BD .. P23 CYM)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 206 boites/Kpr77 (KPR BD .. KPR CLAP)
		Analog, Analog, Analog, Analog,  // 214 boites/Techstar (TS KICK .. TS TOM)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 218 boites/MdTrx (MD BD .. MD CY)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 226 boites/MdEfm (EFM BD .. EFM CY)
		Synth, Synth, Synth, Synth, Synth,  // 234 boites/MdE12 (E12 BD .. E12 RC)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 239 boites/MdPi (PI BD .. PI CC)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 247 boites/Rytm (AR BDHD .. AR RSCL)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog, Synth, Analog,  // 259 boites/Rytm (AR CPCL .. AR NOISE)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 271 boites/Nord (ND KICK .. ND CLAP)
		Analog, Analog,  // 283 boites/VolcaKick (VK KICK .. VK BASS)
		Analog, Analog, Analog, Analog, Analog, Analog,  // 285 boites/VolcaBeats (VB KICK .. VB OH)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 291 monde/Liste (TABLA .. SAGAT)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 303 monde/Liste (KRAKEB .. BR SWISH)
		Synth, Synth, Synth, Synth, Synth, Synth, Analog, Analog,  // 315 boites/Plus (E12 CP .. AR SDAC)
		Analog, Analog, Synth, Synth,  // 323 boites/XBase (XB KICK .. XB REV)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 327 boites/Perkons (PK FOLD .. PK RIDE)
		Analog, Analog, Analog, Analog, Analog,  // 334 boites/Plumbutter (PB GONG .. PB DEER)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 339 boites/Hard (GABBER K .. ANVIL)
		Synth, Synth, Synth, Synth, Synth, Synth,  // 346 boites/Dmx (DMX BD .. DMX RIM)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 352 boites/Tubes (TB KICK .. TB MARAC)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 360 boites/Bent (BN KICK .. BN BELL)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 367 boites/Mouth (MT KICK .. MT WIKI)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 375 boites/Vactrol (LG THUD .. LG TICK)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 382 boites/Mesh (MS KICK .. MS SHEET)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 389 boites/Motors (MO STEP .. MO AIR)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 396 boites/Water (WT PLUNG .. WT FIZZ)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 403 boites/Glass (GL JAR .. GL SHARD)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 411 boites/Paper (PP BOX .. PP SNIP)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 419 boites/Wires (WR MAST .. WR RULER)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 427 boites/Phone (PH FRAME .. PH COINS)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 435 boites/Radio (RD TWEEK .. RD DAWN)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 444 boites/Fauna (FA GROUS .. FA BIRD)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 453 boites/Palmas (PL HEEL .. PL RUB)
		Analog, Analog, Analog, Analog, Analog, Analog, Analog,  // 461 boites/Disco (DS KICK .. DS SIREN)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 468 boites/Larsen (LS KICK .. LS BUZZ)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 475 boites/Prepared (PR LOW .. PR CASE)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 483 boites/Scrap (SC DRUM .. SC GRIND)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 490 boites/Gated (GT KICK .. GT HIT)
		Synth, Synth, Synth, Synth, Synth, Synth,  // 498 boites/Swarm (SW KICK .. SW RISE)
		Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth, Synth,  // 504 boites/Tr707 (707 BD .. 707 RIDE)
	};
	static_assert(sizeof(entries) / sizeof(*entries) == kAllVoices, "classify every new FORET voice");
	return voice >= 0 && voice < kAllVoices ? entries[voice] : Empty;
}
static_assert(voiceNature(kSampleVoice) == VoiceNature::Sample && voiceNature(kNoneVoice) == VoiceNature::Empty);

constexpr int kVoiceFamilies = 9;
constexpr const char* kVoiceFamilyName[kVoiceFamilies] = {"KICK", "SNARE/CLAP", "HATS/CYMB", "TOMS/CONGA", "PERC",
                                                           "HAND DRUM", "TONAL", "SYNTH", "NONE"};
/// Where each family starts in kVoiceOrderBase (the drum boxes left out: kVoiceFamilyFirst below).
constexpr int kVoiceFamilyBase[kVoiceFamilies + 1] = {0, 21, 37, 71, 98, 132, 148, 153, 165, 166};  // (lot 0312, petits) + MORSING in TONAL, BYTEBEAT in SYNTH  // (lot 0312, percus) + SDS KICK, SDS SNR  // (v2 moteurs) + the third block (MBASE 11 a kick, the others SYNTH)  // (reana3) + the second block  // (ultime) + the Basimilus; (SONS4) + the PERCUSSION block
/// (ultime) The places of kVoiceOrder: every circuit voice, SAMPLE not (it is no circuit).
constexpr int kOrderCount = kVoices + kExtVoices + perc::kKinds;  // (SONS4) + the PERCUSSION block
/// Every voice once, in the order of the families, the most useful first in
/// each (the indices of VOICE, Library.hpp's kVoiceShort).
/// (2026-11-03, the sounds by instrument: Sounds.hpp) the order of the fine
/// families inside each: CH, OH, CYMBAL in the hats; RIM, CLAVE, COWBELL,
/// WOOD, SHAKER (the guiro with them), TAMB, METAL in PERC.
/// (2026-11-03, "plus de sons") the voices of Variants.hpp (63 on) after the
/// old ones of their fine family; PSY ZAP, SUB 808, SUB SINE (BASS) in SYNTH.
/// (lot 2412) The voices of the drum boxes (boites/) are not written here: FORET_BOX(sound)
/// is where those of a fine family go, after its others, in the order of the boxes.
#define FORET_BOX(sound) (-1 - static_cast<int>(variant::sound))
constexpr int kVoiceOrderBase[] = {
	0, 16, 37, 23, 63, 64, 65, 66, 67, 68, 69, 70, 155, 158, 71, 72, 106, 107, 122, 130, 163, FORET_BOX(V_KICK),  // (lot 0312, percus) SDS KICK last; (v2 moteurs) MBASE 11 after HARDTAIL; (reana3) HARDTAIL after HARDKICK; (SONS4) AC KICK, CONC BD; KICK: 808 BD, 909 BD, 606 BD, 78 BD, then PSY KICK .. CLICK K; (ultime) BIA KICK, BIA LIQD
	22, 10, 90, 91, 92, FORET_BOX(V_CLAP), 17, 1, 38, 24, 86, 87, 88, 89, 123, 128, 164, FORET_BOX(V_SNARE),  // (lot 0312, percus) SDS SNR last; (SONS4) AC SNARE, BRUSH; SNARE/CLAP: 909 CP, 808 CP, BIG CLAP.., 909 SD, 808 SD, 606 SD, 78 SD, PSY SNR..
	15, 43, 36, 75, 76, 77, 78, 79, 80, 110, 112, 118, FORET_BOX(V_CH),           // (SONS4) AC HAT C, AC PEDAL, 909 CH; HATS: 808 CH, 606 CH, 78 HAT, TIGHT CH .. TICK CH
	14, 42, 81, 82, 83, 84, 85, 111, 119, FORET_BOX(V_OH), 13, 41, 35, 96, 97, 98, 113, 114, 115, 116, 117, 120, 121, FORET_BOX(V_CYMBAL),  // (SONS4) AC HAT O, 909 OH; the cymbals;       808 OH, 606 OH, DARK OH .. PSY OH, 808 CY, 606 CY, 78 CYM, RIDE..
	2, 3, 4, 18, 19, 20, 39, 40, 93, 94, 95, 108, 125, 126, 127, 134, 135, 138, 149, FORET_BOX(V_TOM), 5, 6, 7, 28, 26, 27, 142, 143, FORET_BOX(V_CONGA),  // (SONS4) AC TOMS, TAIKO, TIMBALE, SURDO, SIMMONS; CONGA AC, BONGO AC; TOMS: 808 LT MT HT, 909 LT MT HT, 606 LT HT, PSY TOM.., (ultime) BIA TOM, 808 LC MC HC, 78 LCNG HBNG LBNG
	8, 21, 25, 101, 124, FORET_BOX(V_RIM), 9, 29, 59, FORET_BOX(V_CLAVE), 12, 30, 103, 136, FORET_BOX(V_COWBELL), 58, 102, 141, FORET_BOX(V_WOOD), 11, 31, 57, 33, 99, 100, 140, 145, 153, FORET_BOX(V_SHAKER), 32, 139, 151, FORET_BOX(V_TAMB), 34, 109, 131, 132, 133, 148, 154, FORET_BOX(V_METAL),  // (reana3) VIBRASLP, DAF, WHISTLE; (SONS4) XSTICK, AGOGO, CASTANET, CABASA, SHEKERE, PANDEIRO, TRIANGLE, GONG, TAMTAM, CHIMES; PERC: rims, claves, cowbells, wood, maracas, shaker, guiro, tamb, metal; (ultime) BIA METL
	49, 46, 47, 48, 50, 51, 52, 53, 60, 61, 137, 144, 146, 147, 150, 152, FORET_BOX(V_HAND),  // (reana3) DHOLAK, TAR; (SONS4) CUICA, TALKING, DHOL, MRIDANGM; HAND DRUM: DJEMBE, DRB DOUM TEK KA, BENDIR, RIQQ, TABLA NA GE, CAJON, UDU
	54, 56, 55, 129, 166, FORET_BOX(V_TONAL),                                        // (lot 0312) MORSING; (SONS4) TIMPANI; TONAL: HANG, KALIMBA, BOWL
	45, 44, 157, 104, 159, 160, 161, 162, 165, 156, FORET_BOX(V_FX), 73, 74, FORET_BOX(V_BASS),    // (lot 0312) BYTEBEAT after ZAP; (v2 moteurs) DFAM, then the ticks SDS-V SYNCUSS BLIP ZAP after PSY ZAP; (reana3) SCRATCH; SYNTH: DRUMSYNT, FM DRUM, PSY ZAP; SUB 808, SUB SINE (BASS)
	62,                                                          // NONE
};
#undef FORET_BOX
struct VoiceOrder {
	int count = 0, voice[kOrderCount] = {}, first[kVoiceFamilies + 1] = {};
};
constexpr VoiceOrder makeVoiceOrder() {
	VoiceOrder o;
	int base = 0, f = 0;
	for (int v : kVoiceOrderBase) {
		if (v < 0) {
			for (int b = 0; b < boites::kBoxes; b++)  // (lot 2512) box by box: a late voice of a box stands with its own
				for (int k = perc::kBoxKind; k < perc::kKinds; k++)
					if (perc::isBox(k) && perc::kSound[k] == -1 - v && boites::boxOf(perc::boxKind(k)) == b)
						o.voice[o.count++] = kPercFirst + k;
			for (int k = perc::kWorldKind; k < perc::kLateKind; k++)  // then the world's
				if (perc::kSound[k] == -1 - v)
					o.voice[o.count++] = kPercFirst + k;
			continue;
		}
		if (base == kVoiceFamilyBase[f])
			o.first[f++] = o.count;
		o.voice[o.count++] = v;
		base++;
	}
	o.first[f] = o.count;
	return o;
}
inline constexpr VoiceOrder kVoiceOrdered = makeVoiceOrder();
inline constexpr const int (&kVoiceOrder)[kOrderCount] = kVoiceOrdered.voice;
inline constexpr const int (&kVoiceFamilyFirst)[kVoiceFamilies + 1] = kVoiceOrdered.first;
static_assert(kVoiceFamilyFirst[kVoiceFamilies] == kOrderCount, "every voice in a family");
static_assert(kVoices == 105, "a new voice of the library needs its family here (kVoiceOrder)");

/// Where voice `voice` is in kVoiceOrder.
inline int voicePlace(int voice) {
	for (int i = 0; i < kOrderCount; i++)
		if (kVoiceOrder[i] == voice)
			return i;
	return 0;
}
/// The family of voice `voice` (an index of kVoiceFamilyName).
inline int voiceFamilyOf(int voice) {
	int at = voicePlace(circuitVoice(voice) ? voice : (voice < 0 ? 0 : kVoices - 1));
	int f = 0;
	for (int i = 0; i < kVoiceFamilies; i++)
		if (at >= kVoiceFamilyFirst[i])
			f = i;
	return f;
}
/// The first voice of family `f`.
inline int voiceFamilyFirstVoice(int f) {
	f = f < 0 ? 0 : (f >= kVoiceFamilies ? kVoiceFamilies - 1 : f);
	return kVoiceOrder[kVoiceFamilyFirst[f]];
}
/// The voices of family `f`: how many, and `out` (room for kOrderCount).
inline int voicesOfFamily(int f, int* out) {
	if (f < 0 || f >= kVoiceFamilies)
		return 0;
	int n = 0;
	for (int i = kVoiceFamilyFirst[f]; i < kVoiceFamilyFirst[f + 1]; i++)
		out[n++] = kVoiceOrder[i];
	return n;
}
/// A turn of VOICE: the next voice in the order of the families (`delta` > 0)
/// or the one before. Stops at the ends.
inline int voiceTurn(int voice, int delta) {
	int at = voicePlace(voice);
	at += delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	at = at < 0 ? 0 : (at >= kOrderCount ? kOrderCount - 1 : at);
	return kVoiceOrder[at];
}
/// Shift + a turn of VOICE: the first voice of the next family (`delta` > 0);
/// back (`delta` < 0): the first voice of this family, then of the one before.
/// Stops at the ends.
inline int voiceFamilyJump(int voice, int delta) {
	int f = voiceFamilyOf(voice);
	if (delta > 0)
		return f + 1 < kVoiceFamilies ? voiceFamilyFirstVoice(f + 1) : voice;
	if (delta < 0) {
		if (voicePlace(voice) > kVoiceFamilyFirst[f])
			return voiceFamilyFirstVoice(f);
		return f > 0 ? voiceFamilyFirstVoice(f - 1) : voice;
	}
	return voice;
}

// --- the bank ------------------------------------------------------------------------------
/// The families of the bank's files: the eight of the kits, then a pattern
/// saved alone, then the kits that fit none (USER).
constexpr int kBankPattern = kKitFamilies;
constexpr int kBankUser = kKitFamilies + 1;
constexpr int kBankFamilies = kKitFamilies + 2;
// --- the sounds by instrument (2026-11-03) ---------------------------------------------------
// The fine families of a track's sound: what it is (a closed hat, a clave),
// whatever circuit plays it. Each sits in one of the nine families of the
// voices above (kSoundBroad); the voices' order (kVoiceOrder) walks them in
// this order. Sounds.hpp builds the library of sounds on them.
enum SoundFamily {
	SF_KICK, SF_CLAP, SF_SNARE, SF_CH, SF_OH, SF_CYMBAL, SF_TOM, SF_CONGA, SF_RIM, SF_CLAVE,
	SF_COWBELL, SF_WOOD, SF_SHAKER, SF_TAMB, SF_METAL, SF_HAND, SF_TONAL, SF_BASS, SF_FX, SF_NONE,
	kSoundFamilies
};
/// Eight characters at most (the display's columns).
constexpr const char* kSoundFamilyName[kSoundFamilies] = {
	"KICK", "CLAP", "SNARE", "CH", "OH", "CYMBAL", "TOM", "CONGA", "RIM", "CLAVE",
	"COWBELL", "WOOD", "SHAKER", "TAMB", "METAL", "HANDDRUM", "TONAL", "BASS", "SYNTH/FX", "NONE"};
/// For the panel's menus.
constexpr const char* kSoundFamilyLong[kSoundFamilies] = {
	"KICK", "CLAP", "SNARE", "CH (closed hat)", "OH (open hat)", "CYMBAL / RIDE", "TOM", "CONGA / BONGO", "RIM / CLICK", "CLAVE",
	"COWBELL", "WOOD / BLOCK", "SHAKER / MARACA / GUIRO", "TAMBOURINE", "METAL / BELL", "HAND DRUM", "TONAL (hang, kalimba, bowl, keys)",
	"BASS / SUB", "SYNTH / FX", "NONE (the track silent)"};
/// The family of the voices (kVoiceFamilyName) each fine family sits in.
constexpr int kSoundBroad[kSoundFamilies] = {0, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 6, 7, 7, 8};
/// The fine family of each voice played alone (the indices of VOICE; the
/// voices of Variants.hpp: their own, variant::Def::sound).
constexpr int8_t kVoiceSound[kVariantFirst] = {
	SF_KICK, SF_SNARE, SF_TOM, SF_TOM, SF_TOM, SF_CONGA, SF_CONGA, SF_CONGA, SF_RIM, SF_CLAVE,          // 808 BD .. CL
	SF_CLAP, SF_SHAKER, SF_COWBELL, SF_CYMBAL, SF_OH, SF_CH,                                            // 808 CP .. CH
	SF_KICK, SF_SNARE, SF_TOM, SF_TOM, SF_TOM, SF_RIM, SF_CLAP,                                         // 909
	SF_KICK, SF_SNARE, SF_RIM, SF_CONGA, SF_CONGA, SF_CONGA, SF_CLAVE, SF_COWBELL, SF_SHAKER, SF_TAMB,  // 78 BD .. TAMB
	SF_SHAKER, SF_METAL, SF_CYMBAL, SF_CH,                                                              // 78 GUIRO .. HAT
	SF_KICK, SF_SNARE, SF_TOM, SF_TOM, SF_CYMBAL, SF_OH, SF_CH,                                         // 606
	SF_FX, SF_FX,                                                                                       // FM DRUM, DRUMSYNT
	SF_HAND, SF_HAND, SF_HAND, SF_HAND, SF_HAND, SF_HAND, SF_HAND, SF_HAND,                             // DRB .. TABLA GE
	SF_TONAL, SF_TONAL, SF_TONAL, SF_SHAKER, SF_WOOD, SF_CLAVE, SF_HAND, SF_HAND,                       // HANG .. UDU
	SF_NONE,
};
static_assert(int(SF_KICK) == int(variant::V_KICK) && int(SF_CLAP) == int(variant::V_CLAP) && int(SF_SNARE) == int(variant::V_SNARE) && int(SF_CH) == int(variant::V_CH) && int(SF_OH) == int(variant::V_OH)
                  && int(SF_CYMBAL) == int(variant::V_CYMBAL) && int(SF_TOM) == int(variant::V_TOM) && int(SF_CONGA) == int(variant::V_CONGA) && int(SF_RIM) == int(variant::V_RIM)
                  && int(SF_CLAVE) == int(variant::V_CLAVE) && int(SF_COWBELL) == int(variant::V_COWBELL) && int(SF_WOOD) == int(variant::V_WOOD) && int(SF_SHAKER) == int(variant::V_SHAKER)
                  && int(SF_TAMB) == int(variant::V_TAMB) && int(SF_METAL) == int(variant::V_METAL) && int(SF_HAND) == int(variant::V_HAND) && int(SF_TONAL) == int(variant::V_TONAL)
                  && int(SF_BASS) == int(variant::V_BASS) && int(SF_FX) == int(variant::V_FX),
              "Variants.hpp names the fine families by the same numbers");
/// The fine family of voice `voice` played alone.
constexpr int voiceSoundOf(int voice) {
	return voice == kSampleVoice ? static_cast<int>(SF_FX)  // (2026-11-04) SAMPLE alone: the track's name says what it is (soundFamilyOf)
	     : voice >= kPercFirst ? perc::kSound[voice - kPercFirst]  // (SONS4) the PERCUSSION block
	     : voice > kSampleVoice ? kBia[voice - kExtFirst].sound  // (ultime) the Basimilus
	     : voice >= kVariantFirst ? variant::kDefs[voice - kVariantFirst].sound : kVoiceSound[voice];
}
inline int voiceSoundFamily(int voice) { return voiceSoundOf(voice < 0 ? 0 : (voice >= kAllVoices ? kVoices - 1 : voice)); }

// --- FAMILY (2026-11-03): the fine family chosen first, VOICE inside it -------------------
// The owner: "un nouveau param a cote qui choisit kick et ensuite on navigue
// dans les kicks, pareil pour les autres familles". FAMILY is no param: it is
// the fine family of the track's VOICE (voiceSoundFamily), so nothing new is
// saved, and VOICE's locks, MOD and automation reach every voice as before.
// A turn of FAMILY goes through EMPTY (the NONE voice, first as in every
// list) then the fine families that have a voice, in their order (KICK,
// CLAP, SNARE, CH, OH, CYMBAL, TOM ...); the track's VOICE goes to the voice
// it had last in that family (the surface remembers it, not saved), else the
// first of the family in kVoiceOrder. A turn of VOICE then stays inside the
// family (KICK: only the kicks), and stops at its ends.
struct FamilySteps {
	int count = 0;
	int8_t sf[kSoundFamilies] = {};
};
constexpr FamilySteps makeFamilySteps() {
	FamilySteps f;
	f.sf[f.count++] = SF_NONE;
	for (int s = 0; s < kSoundFamilies; s++) {
		if (s == SF_NONE)
			continue;
		bool any = false;
		for (int i = 0; i < kOrderCount && !any; i++)  // (ultime) every circuit voice, the Basimilus too
			any = voiceSoundOf(kVoiceOrder[i]) == s;
		if (any)
			f.sf[f.count++] = static_cast<int8_t>(s);
	}
	return f;
}
constexpr FamilySteps kFamilySteps = makeFamilySteps();
/// How many places FAMILY has (EMPTY included).
constexpr int kFamilyPlaces = kFamilySteps.count;
/// The fine family at place `p` of FAMILY.
inline int familyAt(int p) { return kFamilySteps.sf[p < 0 ? 0 : (p >= kFamilyPlaces ? kFamilyPlaces - 1 : p)]; }
/// The place of fine family `sf` in FAMILY, -1 = none (a family with no voice).
inline int familyPlace(int sf) {
	for (int p = 0; p < kFamilyPlaces; p++)
		if (kFamilySteps.sf[p] == sf)
			return p;
	return -1;
}
/// The place FAMILY shows for voice `voice`.
inline int familyPlaceOfVoice(int voice) {
	int p = familyPlace(voiceSoundFamily(voice));
	return p < 0 ? 0 : p;
}
/// FAMILY's word for a fine family: EMPTY for NONE.
inline const char* familyName(int sf) { return sf == SF_NONE ? "EMPTY" : kSoundFamilyName[sf < 0 || sf >= kSoundFamilies ? SF_NONE : sf]; }
/// The voices of fine family `sf`, in kVoiceOrder: how many, and `out` (room for kOrderCount).
inline int voicesOfSound(int sf, int* out) {
	int n = 0;
	for (int i = 0; i < kOrderCount; i++)
		if (voiceSoundOf(kVoiceOrder[i]) == sf)
			out[n++] = kVoiceOrder[i];
	return n;
}
/// Where voice `voice` is among the voices of its fine family (0 = the first), and how many there are.
inline int voiceRank(int voice, int* count = nullptr) {
	voice = circuitVoice(voice) ? voice : (voice < 0 ? 0 : kVoices - 1);
	int vs[kOrderCount];
	int n = voicesOfSound(voiceSoundFamily(voice), vs), at = 0;
	for (int i = 0; i < n; i++)
		if (vs[i] == voice)
			at = i;
	if (count)
		*count = n;
	return at;
}
/// A turn of VOICE: the next voice of its fine family (`delta` > 0) or the one
/// before; stops at the ends of the family.
inline int voiceTurnInFamily(int voice, int delta) {
	voice = circuitVoice(voice) ? voice : (voice < 0 ? 0 : kVoices - 1);
	int vs[kOrderCount];
	int n = voicesOfSound(voiceSoundFamily(voice), vs), at = voiceRank(voice);
	at += delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	at = at < 0 ? 0 : (at >= n ? n - 1 : at);
	return n ? vs[at] : voice;
}
/// The voice FAMILY gives in fine family `sf`: `remembered` when it is one
/// of that family (the voice the track had there last), else its first.
inline int familyVoice(int sf, int remembered = -1) {
	if (circuitVoice(remembered) && voiceSoundOf(remembered) == sf)
		return remembered;
	int vs[kOrderCount];
	return voicesOfSound(sf, vs) ? vs[0] : kNoneVoice;
}
/// A turn of FAMILY from voice `voice`: the voice of the next family
/// (`delta` > 0) or of the one before; stops at the ends. `memory`: the
/// voice each fine family had last on the track (kSoundFamilies, -1 = none),
/// or nullptr.
inline int familyTurn(int voice, int delta, const int16_t* memory = nullptr) {
	int p = familyPlaceOfVoice(voice);
	int q = p + (delta > 0 ? 1 : (delta < 0 ? -1 : 0));
	q = q < 0 ? 0 : (q >= kFamilyPlaces ? kFamilyPlaces - 1 : q);
	if (q == p)
		return voice;
	int sf = familyAt(q);
	return familyVoice(sf, memory ? memory[sf] : -1);
}
/// The display's words for a voice: "KICK 3/14 PSY KICK" (EMPTY alone).
inline void voiceFamilyText(int voice, char* out, size_t size) {
	int sf = voiceSoundFamily(voice), n = 0;
	int at = voiceRank(voice, &n);
	if (sf == SF_NONE)
		std::snprintf(out, size, "EMPTY");
	else
		std::snprintf(out, size, "%s %d/%d %s", familyName(sf), at + 1, n, voiceShort(voice));
}
/// FAMILY's column (eight characters): "CH 3/9", "KICK3/14" when it fits, the family alone otherwise.
inline void familyColumn(int voice, char* out, size_t size) {
	int sf = voiceSoundFamily(voice), n = 0;
	int at = voiceRank(voice, &n);
	char b[24];
	std::snprintf(b, sizeof(b), "%s %d/%d", familyName(sf), at + 1, n);
	if (std::strlen(b) > 8)
		std::snprintf(b, sizeof(b), "%s%d/%d", familyName(sf), at + 1, n);
	if (sf == SF_NONE || std::strlen(b) > 8)
		std::snprintf(b, sizeof(b), "%s", familyName(sf));
	std::snprintf(out, size, "%s", b);
}

/// What a track's sound is, from its name and its voice: the name first (a
/// kit's FM DRUM named WOOD is a wood block, a DRUMSYNT named KICK a kick, an
/// 808 BD named SUB a bass), the voice when the name says nothing.
inline int soundFamilyOf(const char* name, int voice) {
	char n[12] = {};
	std::snprintf(n, sizeof(n), "%s", name ? name : "");
	auto is = [&](const char* w) { return !std::strcmp(n, w); };
	auto starts = [&](const char* w) { return !std::strncmp(n, w, std::strlen(w)); };
	int v = voiceSoundFamily(voice);
	if (voice == kNoneVoice)
		return SF_NONE;
	if (is("KICK") || is("BOOM") || is("808"))
		return SF_KICK;
	if (is("SNARE") || is("GHOST"))
		return SF_SNARE;
	if (is("CLAP"))
		return SF_CLAP;
	if (is("RIM") || is("SNAP") || is("CLICK") || is("KNOCK"))
		return SF_RIM;
	if (is("PERC") && v == SF_KICK)  // (relecture) PULSAR23's: a short high hit on the kick's voice, no kick
		return SF_TOM;
	if (is("HAT C") || is("TICK"))
		return SF_CH;
	if (is("HAT O") || is("SWELL"))
		return SF_OH;
	if (is("HAT"))
		return v == SF_OH ? SF_OH : SF_CH;
	if (is("RIDE") || is("CRASH") || is("CYMBAL") || is("NOISE"))
		return SF_CYMBAL;
	if (starts("TOM") || is("RUMBLE"))
		return SF_TOM;
	if (starts("CONGA") || starts("BONGO"))
		return SF_CONGA;
	if (is("CLAVE") || is("CLAVES"))
		return SF_CLAVE;
	if (is("COWBELL"))
		return SF_COWBELL;
	if (is("BELL"))
		return v == SF_COWBELL ? SF_COWBELL : v == SF_TONAL ? SF_TONAL : SF_METAL;
	if (is("WOOD") || is("LOG"))
		return SF_WOOD;
	if (is("SHAKER") || is("MARACA") || is("RAIN") || is("GUIRO"))
		return SF_SHAKER;
	if (is("TAMB"))
		return SF_TAMB;
	if (is("METAL"))
		return SF_METAL;
	if (is("SUB") || is("BASS") || is("THUMP") || is("ACID"))
		return SF_BASS;
	if (is("KEYS") || is("PAD") || is("DING") || is("TAK") || starts("FIELD") || is("KALIMBA") || is("BOWL"))
		return SF_TONAL;
	if (is("ZAP") || is("SPARK") || is("GLOOP") || is("WARP") || is("STAB") || is("DRONE"))
		return SF_FX;
	return v;  // PERC, DOUM, DJ TONE...: what the voice is
}
/// A family of sounds by its short name, -1 = none.
inline int soundFamilyByName(const char* name) {
	if (!name)
		return -1;
	for (int f = 0; f < kSoundFamilies; f++)
		if (!std::strcmp(kSoundFamilyName[f], name))
			return f;
	return -1;
}
/// A turn through the fine families: stops at the ends.
inline int soundFamilyTurn(int f, int delta) {
	f += delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	return f < 0 ? 0 : (f >= kSoundFamilies ? kSoundFamilies - 1 : f);
}

/// In the bank, after the families of above (2026-11-03): a track's sound
/// saved alone, a tag a fine family ("SND CH"), after the kits.
constexpr int kSoundTagBase = kBankFamilies;
constexpr int soundTag(int f) { return kSoundTagBase + f; }
constexpr bool isSoundTag(int tag) { return tag >= kSoundTagBase && tag < kSoundTagBase + kSoundFamilies; }
constexpr int soundOfTag(int tag) { return isSoundTag(tag) ? tag - kSoundTagBase : -1; }
constexpr const char* kSoundBankName[kSoundFamilies] = {
	"SND KICK", "SND CLAP", "SND SNARE", "SND CH", "SND OH", "SND CYMBAL", "SND TOM", "SND CONGA", "SND RIM", "SND CLAVE",
	"SND COWBELL", "SND WOOD", "SND SHAKER", "SND TAMB", "SND METAL", "SND HANDDRUM", "SND TONAL", "SND BASS", "SND SYNTH/FX", "SND NONE"};

inline const char* bankFamilyName(int tag) {
	if (tag >= 0 && tag < kKitFamilies)
		return kKitFamilyName[tag];
	if (isSoundTag(tag))
		return kSoundBankName[soundOfTag(tag)];
	return tag == kBankPattern ? "PATTERN" : "USER";
}
/// A family of the bank by its name (as a file writes it), -1 = none of them.
inline int bankFamilyByName(const char* name) {
	if (!name || !name[0])
		return -1;
	for (int t = 0; t < kBankFamilies; t++)
		if (!std::strcmp(bankFamilyName(t), name))
			return t;
	if (!std::strcmp(name, "INIT"))
		return kKitHardPsy;  // (v2 styles rythme) the family's name before
	return -1;
}
/// The family of a kit from its content (`params`: kParams values): that of
/// the factory kit whose tracks have the most voices in common with it, five
/// of the eight at least (on a tie, the first in Browse's order), else USER.
/// UI thread, tests (builds the factory once).
inline int guessKitFamily(const float* params) {
	struct Voices {
		int v[kKits][kTracks];
		Voices() {
			auto k = std::make_unique<KitSound>();
			auto p = std::make_unique<Pattern>();
			for (int i = 0; i < kKits; i++) {
				factoryKit(i, *k, *p);
				for (int t = 0; t < kTracks; t++)
					v[i][t] = static_cast<int>(std::lround(k->params[trackParam(t, TP_VOICE)]));
			}
		}
	};
	static const Voices factory;
	int best = -1, bestScore = 4;
	for (int s = 0; s < kKitFamilies * 8; s++) {
		int kit = kKitFamilyKits[s / 8][s % 8];
		if (kit < 0)
			continue;
		int score = 0;
		for (int t = 0; t < kTracks; t++)
			score += static_cast<int>(std::lround(params[trackParam(t, TP_VOICE)])) == factory.v[kit][t];
		if (score > bestScore) {
			bestScore = score;
			best = kit;
		}
	}
	return best < 0 ? kBankUser : kitFamilyOf(best);
}
/// The next family a kit of the bank can be moved to (Browse USER, encoder 3;
/// the panel): the eight of the kits and USER. A pattern stays PATTERN.
inline int bankFamilyTurn(int tag, int delta) {
	if (tag == kBankPattern)
		return tag;
	if (isSoundTag(tag))  // a track's sound: another family of sounds
		return soundTag(soundFamilyTurn(soundOfTag(tag), delta));
	// The order of the turn: the eight, then USER.
	int at = tag == kBankUser || tag < 0 || tag >= kKitFamilies ? kKitFamilies : tag;
	at += delta > 0 ? 1 : (delta < 0 ? -1 : 0);
	at = at < 0 ? 0 : (at > kKitFamilies ? kKitFamilies : at);
	return at == kKitFamilies ? kBankUser : at;
}

}  // namespace foret
