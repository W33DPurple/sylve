#pragma once
// FORÊT — the kits of the hard, psy and chill styles (lot v2 styles rythme,
// 2026-11-23), after the 43 of before (the numbers saved in patches keep
// their kit). Included by Kits.hpp after KitWriter; factoryKit() hands them
// over from kRythmeKitFirst on. They are the first kits of GEN's styles of
// the third and fourth pages (GenSound.hpp kStyleKits) and they wear the
// types of DRIVE of the v1 lot (core/Drive.hpp: the track's insert state).
//   TRIBE     tribe / tekno at 175: the long dark kick through STACK (the
//             sound systems' two pedals), tribal toms rolling, the 909's open
//             hat on the off-beat, metal, the snare's roll on FILL
//   GABBER    hardcore at 190: a 909 kick crushed HARD with the tonal tail of
//             HARDTAIL under it (DIGITAL), the open hat off the beat, a snare
//             on 4, the crash every four bars, a zap
//   RUMBLE    hard techno at 150: the punch on the beat, the rumble (the long
//             dark kick in the reverb, low-passed, ducked, TUBE) on the off
//             sixteenths, the clap, the ride, ticks, metal (RECTIFY)
//   FULLON    full-on at 145: the short psy kick (TUBE), the tight clap,
//             sixteenths of hat, the open hat off the beat, psy toms, a zap
//   DARKPSY   dark psy at 150: the short kick, ticks rolling in threes, metal
//             through RECTIFY, a wood through FOLD, zaps in the echo
//   HITECH    hi-tech at 190: the click of a kick (HARD), ticks and FM hats
//             rolling in 4, 6 and 8 a step (DIGITAL), blips, zaps (FOLD), the
//             SDS-V's ticks
//   DOWNTMPO  downtempo / trip-hop at 90: a round kick, a dusty snare, swung
//             hats, a rim in the echo, keys, the sub, tape
// (v4 balayage, 2026-11-23) one more, after them:
//   INDUS     industrial techno at 138: a 909 kick crushed HARD, a clank (the
//             Basimilus' METAL tuned low, RECTIFY) and an anvil (the same, high
//             and short), a pipe (the Basimilus' skin through FOLD), the
//             tam-tam struck short, metal hats, a snare through DIGITAL, a
//             hangar of a reverb. GEN SOUND of INDUS adds metal bodies (the
//             MODAL layer) on its percussion.
#include "../../core/Drive.hpp"

#include <cstring>

namespace foret {

constexpr int kRythmeKitFirst = 43;
constexpr int kRythmeKits = 8;  // (v4 balayage) + INDUS

/// The voice of variant `name` (Variants.hpp) as an instrument number; a name
/// not found is the 909's kick (tests check every name used is found).
inline int variantNamed(const char* name) {
	for (int i = 0; i < variant::kVariants; i++)
		if (!std::strcmp(variant::kDefs[i].name, name))
			return kVariantInstrument + i;
	return lib::I909_BD;
}

inline void rythmeKit(int index, KitWriter& w) {
	using namespace lib;
	using namespace core::drive;
	auto P = [](int k) { return percInstrument(k); };
	auto V = [](const char* n) { return variantNamed(n); };
	switch (index) {
		default:
		case kRythmeKitFirst: {  // TRIBE
			w.sound(0, "KICK", V("RUMBLE K"), 0.84f, 0.5f, {{TP_DECAY, 0.6f}});
			w.fx(0, {{TF_DRIVE, 0.5f}});
			w.drive(0, DT_STACK);
			w.sound(1, "CLAP", I909_CP, 0.52f, 0.5f, {{TP_DECAY, 0.4f}});
			w.fx(1, {{TF_VERB, 0.2f}, {TF_DRIVE, 0.25f}});
			w.drive(1, DT_FUZZ);
			w.sound(2, "HAT C", P(perc::H909_CH), 0.4f, 0.58f);
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(3, "HAT O", P(perc::H909_OH), 0.42f, 0.42f, {{TP_DECAY, 0.02f}});
			w.fx(3, {{TF_PAMT, 1.f}});
			w.sound(4, "TOM HI", I909_LT, 0.48f, 0.34f, {{TP_TUNE, 0.58f}, {TP_DECAY, 0.4f}});
			w.fx(4, {{TF_DRIVE, 0.3f}, {TF_ECHO, 0.12f}});
			w.drive(4, DT_TUBE);
			w.sound(5, "TOM LO", I909_LT, 0.5f, 0.66f, {{TP_TUNE, 0.32f}, {TP_DECAY, 0.5f}});
			w.fx(5, {{TF_DRIVE, 0.3f}});
			w.drive(5, DT_TUBE);
			w.sound(6, "METAL", V("METAL CH"), 0.32f, 0.3f);
			w.fx(6, {{TF_ECHO, 0.25f}});
			w.sound(7, "SNARE", I909_SD, 0.5f, 0.54f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.35f}});
			w.fx(7, {{TF_VERB, 0.15f}, {TF_DRIVE, 0.2f}});
			w.drive(7, DT_HARD);
			w.alt(0, {{TP_DECAY, 0.8f}});  // the tail longer
			w.alt(4, {{TP_TUNE, 0.68f}});
			w.alt(7, {{TP_DECAY, 0.15f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").probBelow(1, 100, 85);
			w.steps(2, "x..xx..xx..xx..x").probBelow(2, 64, 75);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "......x....x..x.").late(4, 2);
			w.steps(5, "..x.....x.x....o").probBelow(5, 64, 60);
			w.steps(6, "...x..x....x..x.").probBelow(6, 100, 70);
			w.steps(7, "........................oxoxxxxx");
			for (int i = 24; i < 32; i++)
				w.cond(7, i, COND_FILL);
			w.ratchet(7, 30, 2).ratchet(7, 31, 4);
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.5f}, {M_TAPE, 0.3f}});
		} break;
		case kRythmeKitFirst + 1: {  // GABBER
			w.sound(0, "KICK", I909_BD, 0.84f, 0.5f, {{TP_TUNE, 0.3f}, {TP_DECAY, 0.62f}, {TP_C1, 0.8f}, {TP_C2, 0.8f}});
			w.fx(0, {{TF_DRIVE, 0.7f}, {TF_PENV, 0.55f}, {TF_PTIME, 0.2f}});
			w.drive(0, DT_HARD);
			w.sound(1, "TAIL", P(perc::HARDTAIL), 0.5f, 0.5f, {{TP_DECAY, 0.55f}});
			w.fx(1, {{TF_DRIVE, 0.45f}, {TF_DUCK, 0.3f}});
			w.drive(1, DT_DIGITAL);
			w.sound(2, "SNARE", I909_SD, 0.5f, 0.5f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.45f}});
			w.fx(2, {{TF_VERB, 0.2f}, {TF_DRIVE, 0.35f}});
			w.drive(2, DT_DIGITAL);
			w.sound(3, "CLAP", V("BIG CLAP"), 0.48f, 0.5f);
			w.fx(3, {{TF_VERB, 0.25f}});
			w.sound(4, "HAT O", V("PSY OH"), 0.44f, 0.42f);
			w.fx(4, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(5, "HAT C", P(perc::H909_CH), 0.6f, 0.6f);  // (v10) 0.34: -54 LUFS, under the kick (the other 909 CH -44 .. -47)
			w.sound(6, "CRASH", P(perc::H909_CRASH), 0.34f, 0.5f);
			w.sound(7, "ZAP", V("PSY ZAP"), 0.34f, 0.5f);
			w.fx(7, {{TF_ECHO, 0.35f}, {TF_DRIVE, 0.3f}});
			w.drive(7, DT_FUZZ);
			w.alt(0, {{TP_DECAY, 0.8f}});
			w.alt(2, {{TP_DECAY, 0.2f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "x...x...x...x...");
			w.steps(2, "............x...............oxxx");
			for (int i = 28; i < 32; i++)
				w.cond(2, i, COND_FILL);
			w.ratchet(2, 31, 4);
			w.steps(3, "....x.......x...").probBelow(3, 100, 60);
			w.steps(4, "..x...x...x...x.");
			w.steps(5, "x...xo..x...xo..").probBelow(5, 100, 55);
			w.steps(6, "x...............................................................");
			w.steps(7, "............................x...").cond(7, 28, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.6f}, {M_TAPE, 0.2f}, {M_SC_RELEASE, 0.25f}});
		} break;
		case kRythmeKitFirst + 2: {  // RUMBLE
			w.sound(0, "KICK", V("TEKPUNCH"), 0.84f, 0.5f);
			w.fx(0, {{TF_DRIVE, 0.45f}});
			w.drive(0, DT_HARD);
			w.sound(1, "RUMBLE", V("RUMBLE K"), 0.58f, 0.5f, {{TP_TUNE, 0.35f}, {TP_DECAY, 0.85f}});
			w.fx(1, {{TF_FTYPE, FK_LP24}, {TF_CUTOFF, 0.3f}, {TF_RESO, 0.3f}, {TF_VERB, 0.7f}, {TF_DUCK, 0.95f}, {TF_DRIVE, 0.55f}});
			w.drive(1, DT_TUBE);
			w.sound(2, "CLAP", I909_CP, 0.52f, 0.5f, {{TP_DECAY, 0.4f}});
			w.fx(2, {{TF_VERB, 0.3f}, {TF_DRIVE, 0.3f}});
			w.drive(2, DT_HARD);
			w.sound(3, "TICK", V("TICK CH"), 0.42f, 0.6f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(4, "RIDE", P(perc::H909_RIDE), 0.3f, 0.64f);
			w.sound(5, "HAT O", P(perc::H909_OH), 0.36f, 0.4f, {{TP_DECAY, 0.07f}});
			w.sound(6, "METAL", V("METAL CH"), 0.34f, 0.36f);
			w.fx(6, {{TF_ECHO, 0.3f}, {TF_DRIVE, 0.35f}});
			w.drive(6, DT_RECT);
			w.sound(7, "PERC", V("FM TOM"), 0.38f, 0.62f);
			w.fx(7, {{TF_ECHO, 0.3f}});
			w.alt(1, {{TP_DECAY, 1.f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "..xo..xo..xo..xo");
			w.steps(2, "....x.......x...").on(2, 14, 64).cond(2, 14, COND_FILL);
			w.steps(3, "xxxxxxxxxxxxxx.x").probBelow(3, 100, 85);
			w.steps(4, "..x...x...x...x.");
			w.steps(5, "..............x.").cond(5, 14, ratioCond(1, 2));
			w.euclid(6, 16, 5, 3, 90);
			w.euclid(7, 16, 3, 2, 90);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.6f}, {M_GLUE, 0.55f}, {M_TAPE, 0.2f}, {M_SC_RELEASE, 0.3f}});
		} break;
		case kRythmeKitFirst + 3: {  // FULLON
			w.sound(0, "KICK", V("PSY KICK"), 0.86f, 0.5f, {{TP_DECAY, 0.42f}});
			w.fx(0, {{TF_DRIVE, 0.2f}});
			w.drive(0, DT_TUBE);
			w.insert(0, core::IFX_TRANSIENT, 1.f, {{sons4::TS_ATTACK, 0.72f}, {sons4::TS_SUSTAIN, 0.5f}});  // (lot 0812) the attack up
			w.sound(1, "CLAP", V("TIGHT CP"), 0.54f, 0.48f);
			w.fx(1, {{TF_VERB, 0.25f}});
			w.sound(2, "HAT C", V("TIGHT CH"), 0.42f, 0.58f);
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.55f}});
			w.sound(3, "HAT O", V("PSY OH"), 0.44f, 0.42f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}, {TF_VERB, 0.1f}});
			w.sound(4, "TOM", V("PSY TOM"), 0.44f, 0.34f);
			w.fx(4, {{TF_ECHO, 0.18f}});
			w.sound(5, "RIM", V("PSY RIM"), 0.36f, 0.68f);
			w.sound(6, "SHAKER", V("TIGHT SH"), 0.38f, 0.62f);
			w.sound(7, "ZAP", V("PSY ZAP"), 0.36f, 0.5f);
			w.fx(7, {{TF_ECHO, 0.4f}, {TF_VERB, 0.25f}});
			w.alt(0, {{TP_DECAY, 0.6f}});
			w.alt(4, {{TP_TUNE, 0.65f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...").on(1, 15, 64).cond(1, 15, COND_FILL).ratchet(1, 15, 3);
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 85);
			w.steps(3, "..x...x...x...x.");
			w.euclid(4, 16, 5, 1, 90);
			w.steps(5, "...x.....x.....x").late(5, 2).probBelow(5, 100, 80);
			w.steps(6, "oxoxoxoxoxoxoxox").late(6, 3).probBelow(6, 64, 80);
			w.steps(7, "................................");
			w.on(7, 28, 100).cond(7, 28, ratioCond(2, 2)).ratchet(7, 28, 4);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.45f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.3f}});
		} break;
		case kRythmeKitFirst + 4: {  // DARKPSY
			w.sound(0, "KICK", V("PSY KICK"), 0.86f, 0.5f, {{TP_DECAY, 0.38f}, {TP_TUNE, 0.46f}});
			w.fx(0, {{TF_DRIVE, 0.3f}});
			w.drive(0, DT_TUBE);
			w.insert(0, core::IFX_TRANSIENT, 1.f, {{sons4::TS_ATTACK, 0.72f}, {sons4::TS_SUSTAIN, 0.5f}});  // (lot 0812) the attack up
			w.sound(1, "SNARE", V("SYN SNR"), 0.46f, 0.5f);
			w.fx(1, {{TF_VERB, 0.35f}});
			w.sound(2, "TICK", V("TICK CH"), 0.42f, 0.6f);
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(3, "HAT O", V("DARK OH"), 0.42f, 0.4f);
			w.sound(4, "METAL", V("METAL CH"), 0.34f, 0.3f);
			w.fx(4, {{TF_DRIVE, 0.35f}, {TF_ECHO, 0.25f}});
			w.drive(4, DT_RECT);
			w.sound(5, "WOOD", V("FM WOOD"), 0.4f, 0.7f);
			w.fx(5, {{TF_DRIVE, 0.3f}});
			w.drive(5, DT_FOLD);
			w.sound(6, "ZAP", V("PSY ZAP"), 0.34f, 0.5f);
			w.fx(6, {{TF_ECHO, 0.45f}, {TF_VERB, 0.3f}});
			w.sound(7, "TOM", V("FM TOM"), 0.4f, 0.36f, {{TP_TUNE, 0.35f}});
			w.fx(7, {{TF_ECHO, 0.2f}});
			w.alt(2, {{TP_DECAY, 0.15f}});
			w.alt(5, {{TP_TUNE, 0.7f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "............x..o").probBelow(1, 100, 70);
			w.steps(2, "xo.xxo.xxo.xxo.x").probBelow(2, 64, 80).ratchet(2, 7, 3).ratchet(2, 15, 3);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "x..x..x...x..x..").probBelow(4, 100, 80);
			w.steps(5, "..x.o.x..x.o.x.x").late(5, 2).probBelow(5, 64, 70);
			w.steps(6, "................................").on(6, 22, 100).cond(6, 22, ratioCond(1, 2));
			w.euclid(7, 16, 3, 1, 85);
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.5f}, {M_ECHO_TONE, 0.35f}, {M_VERB_SIZE, 0.5f}, {M_GLUE, 0.3f}});
		} break;
		case kRythmeKitFirst + 5: {  // HITECH
			w.sound(0, "KICK", V("PSY KICK"), 0.86f, 0.5f, {{TP_DECAY, 0.3f}});
			w.fx(0, {{TF_DRIVE, 0.3f}});
			w.drive(0, DT_HARD);
			w.sound(1, "CLAP", V("TIGHT CP"), 0.5f, 0.5f);
			w.fx(1, {{TF_VERB, 0.2f}});
			w.sound(2, "TICK", V("TICK CH"), 0.42f, 0.6f);
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.62f}});
			w.sound(3, "HAT O", V("PSY OH"), 0.4f, 0.42f);
			w.sound(4, "FM HAT", V("FM HAT"), 0.36f, 0.34f);
			w.fx(4, {{TF_DRIVE, 0.3f}});
			w.drive(4, DT_DIGITAL);
			w.sound(5, "BLIP", P(perc::BLIP), 0.34f, 0.7f, {{TP_DECAY, 0.2f}, {TP_TUNE, 0.65f}});
			w.fx(5, {{TF_ECHO, 0.25f}});
			w.sound(6, "ZAP", P(perc::ZAP), 0.34f, 0.3f, {{TP_DECAY, 0.25f}});
			w.fx(6, {{TF_DRIVE, 0.3f}, {TF_ECHO, 0.2f}});
			w.drive(6, DT_FOLD);
			w.sound(7, "SDS-V", P(perc::SDSV), 0.4f, 0.56f, {{TP_DECAY, 0.2f}});
			w.alt(2, {{TP_DECAY, 0.1f}});
			w.alt(5, {{TP_TUNE, 0.8f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "............x...").probBelow(1, 100, 80);
			w.steps(2, "xx.xxx.xxx.xxx.x").probBelow(2, 100, 80).ratchet(2, 3, 4).ratchet(2, 7, 6).ratchet(2, 11, 4).ratchet(2, 15, 8);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, ".x...x.x.x...x.x").probBelow(4, 100, 70).ratchet(4, 7, 6).ratchet(4, 13, 4);
			w.steps(5, "x..x..x...x.x..x").probBelow(5, 100, 75).ratchet(5, 10, 4);
			w.steps(6, "......x.......x.").probBelow(6, 100, 70).ratchet(6, 14, 8);
			w.steps(7, "...x.......x..x.").probBelow(7, 100, 80);
			w.machine({{M_ECHO_TIME, 2.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.35f}});
		} break;
		case kRythmeKitFirst + 6: {  // DOWNTMPO
			w.sound(0, "KICK", V("DUB KICK"), 0.84f, 0.5f);
			w.fx(0, {{TF_DRIVE, 0.15f}});
			w.sound(1, "SNARE", V("LOFI SN"), 0.56f, 0.5f);
			w.fx(1, {{TF_VERB, 0.3f}, {TF_CRUSH, 0.15f}});
			w.sound(2, "HAT", I808_CH, 0.6f, 0.62f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.3f}});  // (v10) 0.38
			w.fx(2, {{TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.97f}});  // (v10) 0.75 (3.6 kHz) closed the hat: -66.8 LUFS, not heard
			w.sound(3, "HAT O", I808_OH, 0.32f, 0.4f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.35f}});
			w.sound(4, "RIM", I808_RS, 0.34f, 0.66f);
			w.fx(4, {{TF_ECHO, 0.35f}});
			w.sound(5, "SHAKER", V("SOFT SH"), 0.32f, 0.36f);
			w.sound(6, "KEYS", ISYN_FM, 0.34f, 0.5f,
			        {{TP_TUNE, 0.58f}, {TP_DECAY, 0.6f}, {TP_C1, 0.25f}, {TP_C2, 0.45f}, {TP_X1, 0.f}, {TP_X2, 0.2f}, {TP_X3, 0.1f}, {TP_X4, 0.55f}});
			w.fx(6, {{TF_ECHO, 0.4f}, {TF_VERB, 0.35f}, {TF_FTYPE, FK_LP}, {TF_CUTOFF, 0.62f}});
			w.sound(7, "SUB", V("SUB 808"), 0.54f, 0.5f);
			w.fx(7, {{TF_DUCK, 0.4f}});
			w.steps(0, "X......x..x.....X.........x.....");
			w.steps(1, "....X.......X.......X.......X..o");
			w.steps(2, "x.x.x.x.x.x.xo..").late(2, 5).probBelow(2, 100, 90);
			w.steps(3, "..............x.").cond(3, 14, ratioCond(1, 2));
			w.steps(4, ".......x.........x.....x........").probBelow(4, 100, 70);
			w.steps(5, "oxoxoxoxoxoxoxox").late(5, 4).probBelow(5, 64, 70);
			w.steps(6, "x.......................x.......").lock(6, 24, TP_TUNE, 0.52f);
			w.steps(7, "x......x..x.....x.........x.....");
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.35f}, {M_VERB_SIZE, 0.45f}, {M_TAPE, 0.5f}, {M_GLUE, 0.3f}});
		} break;
		case kRythmeKitFirst + 7: {  // (v4 balayage) INDUS
			const int metl = foret::kExtInstrument + 3, btom = foret::kExtInstrument + 2;  // BIA METL, BIA TOM
			w.sound(0, "KICK", I909_BD, 0.84f, 0.5f, {{TP_TUNE, 0.28f}, {TP_DECAY, 0.5f}, {TP_C1, 0.7f}});
			w.fx(0, {{TF_DRIVE, 0.55f}, {TF_PENV, 0.4f}});
			w.drive(0, DT_HARD);
			w.sound(1, "CLANK", metl, 0.46f, 0.36f, {{TP_TUNE, 0.32f}, {TP_DECAY, 0.35f}});
			w.fx(1, {{TF_DRIVE, 0.4f}, {TF_VERB, 0.3f}});
			w.drive(1, DT_RECT);
			w.sound(2, "SNARE", I909_SD, 0.5f, 0.52f, {{TP_TUNE, 0.42f}, {TP_DECAY, 0.4f}});
			w.fx(2, {{TF_VERB, 0.35f}, {TF_DRIVE, 0.4f}});
			w.drive(2, DT_DIGITAL);
			w.sound(3, "HAT", V("METAL CH"), 0.38f, 0.62f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(4, "HAT O", V("METAL OH"), 0.34f, 0.4f);
			w.fx(4, {{TF_DRIVE, 0.25f}});
			w.drive(4, DT_RECT);
			w.sound(5, "ANVIL", metl, 0.4f, 0.66f, {{TP_TUNE, 0.7f}, {TP_DECAY, 0.18f}});
			w.fx(5, {{TF_ECHO, 0.25f}, {TF_DRIVE, 0.3f}});
			w.drive(5, DT_HARD);
			w.sound(6, "PIPE", btom, 0.42f, 0.3f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.25f}});
			w.fx(6, {{TF_DRIVE, 0.45f}, {TF_ECHO, 0.2f}});
			w.drive(6, DT_FOLD);
			w.sound(7, "TAMTAM", P(perc::TAMTAM), 0.34f, 0.55f, {{TP_DECAY, 0.3f}});
			w.fx(7, {{TF_VERB, 0.45f}, {TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.3f}});
			w.alt(1, {{TP_TUNE, 0.4f}});
			w.alt(5, {{TP_TUNE, 0.82f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "...x..x....x.x..").probBelow(1, 100, 75);
			w.steps(2, "....x.......x...").on(2, 15, 64).cond(2, 15, COND_FILL);
			w.steps(3, "x..xxo.xx..xxo.x").probBelow(3, 100, 80);
			w.steps(4, "..x...x...x...x.").probBelow(4, 100, 70);
			w.euclid(5, 16, 5, 1, 95);
			w.euclid(6, 16, 3, 6, 90);
			w.steps(7, "x...............................").cond(7, 0, ratioCond(1, 2));
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.75f}, {M_GLUE, 0.55f}, {M_TAPE, 0.25f}});
		} break;
	}
}

}  // namespace foret
