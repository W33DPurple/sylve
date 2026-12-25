#pragma once
// FORÊT — the factory kits of the PERCUSSION block (SONS4, 2026-11-18), after
// the 32 of Kits.hpp (the numbers saved in patches keep their kit). Included
// by Kits.hpp after KitWriter; factoryKit() hands them over from
// kPercKitFirst on.
//   ACOUSTIC  a funk kit at 100: the acoustic kick, the snare with its ghost
//             notes, the hi-hat (its pedal on the pressure), a ride, two toms
//             and a crash on FILL
//   JAZZ      brushes at 120 swung: the ride's spang-a-lang, the hi-hat's foot
//             on 2 and 4, the brush (press = the sweep), a feathered kick
//   LATIN     salsa: the son clave 3-2, the cascara on the timbales' shell,
//             the conga's tumbao (open, muff, slap), bongos, the cowbell's
//             beats, a guiro of cabasa, the surdo under it
//   ORCHESTRA the cinema's: timpani in Core's key, the concert bass drum, a
//             snare roll on FILL, the triangle, a crash, a gong, a tam-tam
//             swelling, taiko
//   WORLD     talking drum, dhol, shekere, mridangam, wind chimes, agogo,
//             pandeiro, a cuíca: the percussion of three continents over a kick
// Their tracks with a pedal or a hand that chokes (the hi-hats, the
// cymbals, the brush, the talking drum) have the pressure's amount (P.Amt) at
// its top: the whole of the gesture under the finger.
namespace foret {

constexpr int kPercKitFirst = 32;
constexpr int kPercKits = 5;

/// A voice of the PERCUSSION block as an instrument number (KitWriter::sound).
constexpr int percInstrument(int kind) { return kPercInstrument + kind; }

inline void percKit(int index, KitWriter& w) {
	using namespace lib;
	auto P = [](int k) { return percInstrument(k); };
	switch (index) {
		default:
		case kPercKitFirst: {  // ACOUSTIC
			w.sound(0, "KICK", P(perc::AK_KICK), 0.86f, 0.5f);
			w.sound(1, "SNARE", P(perc::AK_SNARE), 0.66f, 0.52f);
			w.fx(1, {{TF_VERB, 0.14f}});
			w.sound(2, "HAT C", P(perc::HAT_C), 0.46f, 0.62f);
			w.sound(3, "HAT O", P(perc::HAT_O), 0.4f, 0.6f, {{TP_C1, 0.15f}});
			w.fx(3, {{TF_PAMT, 1.f}});
			w.sound(4, "RIDE", P(perc::RIDE), 0.36f, 0.32f);
			w.fx(4, {{TF_PAMT, 1.f}, {TF_VERB, 0.1f}});
			w.sound(5, "TOM", P(perc::AK_TOM_HI), 0.58f, 0.42f);
			w.sound(6, "FLOOR", P(perc::AK_TOM_FLOOR), 0.62f, 0.66f);
			w.sound(7, "CRASH", P(perc::CRASH), 0.4f, 0.38f);
			w.fx(7, {{TF_PAMT, 1.f}, {TF_VERB, 0.12f}});
			w.alt(1, {{TP_C2, 1.f}});   // a rimshot
			w.alt(2, {{TP_C2, 0.9f}});  // the shoulder of the stick
			w.alt(3, {{TP_C1, 0.45f}}); // half open
			w.alt(4, {{TP_C2, 1.f}});   // the bell
			w.alt(5, {{TP_TUNE, 0.42f}});
			w.alt(7, {{TP_DECAY, 0.3f}});
			w.steps(0, "X.x.......x.o...");
			w.steps(1, "....X..-.-..X..-").probBelow(1, 40, 75);
			w.steps(2, "xoxoxoxoxoxoxo.o");
			w.steps(3, "..............x.");
			w.steps(4, "................");
			w.steps(5, "............o.o.").cond(5, 12, ratioCond(2, 2)).cond(5, 14, COND_FILL);  // a tom every other bar, the fill on FILL
			w.steps(6, "...............x").cond(6, 15, ratioCond(2, 2));
			w.steps(7, "X...............................").cond(7, 0, ratioCond(1, 2));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.28f}, {M_VERB_TONE, 0.55f}, {M_GLUE, 0.3f}});
		} break;
		case kPercKitFirst + 1: {  // JAZZ
			w.sound(0, "KICK", P(perc::AK_KICK), 0.7f, 0.5f, {{TP_C1, 0.1f}, {TP_C2, 0.2f}});
			w.sound(1, "BRUSH", P(perc::AK_BRUSH), 0.62f, 0.54f);
			w.fx(1, {{TF_PAMT, 1.f}, {TF_VERB, 0.18f}});
			w.sound(2, "PEDAL", P(perc::HAT_PEDAL), 0.48f, 0.64f);
			w.sound(3, "RIDE", P(perc::RIDE), 0.48f, 0.36f, {{TP_DECAY, 0.6f}});
			w.fx(3, {{TF_PAMT, 1.f}, {TF_VERB, 0.15f}});
			w.sound(4, "XSTICK", P(perc::AK_XSTICK), 0.42f, 0.56f);
			w.sound(5, "TOM", P(perc::AK_TOM_MID), 0.52f, 0.42f, {{TP_C2, 0.5f}});
			w.sound(6, "FLOOR", P(perc::AK_TOM_FLOOR), 0.56f, 0.68f, {{TP_C2, 0.5f}});
			w.sound(7, "SPLASH", P(perc::SPLASH), 0.36f, 0.3f);
			w.fx(7, {{TF_PAMT, 1.f}, {TF_VERB, 0.15f}});
			w.alt(1, {{TP_C2, 0.9f}});
			w.alt(3, {{TP_C2, 1.f}});
			w.steps(0, "o.......o.......").probBelow(0, 64, 70);
			w.steps(1, "....x.......x..-").probBelow(1, 40, 60);
			w.steps(2, "....x.......x...");
			w.steps(3, "x...x..xx...x..x");
			// The triplet swing: the "a" of each beat a third of a beat after it.
			w.micro(3, 7, -8).micro(3, 15, -8).micro(1, 15, -8);
			w.steps(4, "...........o....").prob(4, 11, 40);
			w.steps(5, "..............o.").cond(5, 14, ratioCond(2, 2));
			w.steps(6, "...............o").cond(6, 15, ratioCond(4, 4));
			w.steps(7, "................................X...............................").cond(7, 32, ratioCond(1, 2));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.25f}, {M_VERB_SIZE, 0.35f}, {M_VERB_TONE, 0.5f}, {M_TAPE, 0.25f}, {M_GLUE, 0.2f}});
		} break;
		case kPercKitFirst + 2: {  // LATIN
			w.sound(0, "KICK", P(perc::SURDO), 0.82f, 0.5f, {{TP_TUNE, 0.55f}, {TP_C1, 0.2f}});
			w.sound(1, "CONGA", P(perc::CONGA), 0.62f, 0.38f);
			w.sound(2, "CASCARA", P(perc::TIMBALE), 0.4f, 0.66f, {{TP_C2, 1.f}});
			w.sound(3, "CLAVE", acousticInstrument(acoustic::CLAVES), 0.42f, 0.58f);
			w.sound(4, "COWBELL", P(perc::AGOGO), 0.36f, 0.7f);
			w.sound(5, "BONGO", P(perc::BONGO), 0.52f, 0.3f);
			w.sound(6, "GUIRO", P(perc::CABASA), 0.36f, 0.42f, {{TP_DECAY, 0.4f}});
			w.sound(7, "TIMBALE", P(perc::TIMBALE), 0.54f, 0.6f, {{TP_C2, 0.45f}});
			w.fx(7, {{TF_VERB, 0.15f}});
			w.alt(1, {{TP_C2, 1.f}});   // the slap
			w.alt(5, {{TP_C2, 1.f}});
			w.alt(4, {{TP_C2, 1.f}});   // the high bell
			w.alt(7, {{TP_TUNE, 0.4f}});
			w.steps(0, "x.......x.......").probBelow(0, 64, 80);
			// The tumbao: the slap on 2, the open tones on 4 and its "and".
			w.steps(1, "-...x.....xo-.xo").lock(1, 4, TP_C2, 1.f).lock(1, 10, TP_C2, 0.33f).lock(1, 14, TP_C2, 0.33f).lock(1, 12, TP_C2, 0.66f);
			w.steps(2, "x.xx.x.xx.x.x.xx");
			w.steps(3, "x..x..x...x.x...");
			w.steps(4, "x...x...x...x...");
			w.steps(5, "xoxoxoxoxoxoxoxo").late(5, 2).probBelow(5, 64, 70);
			w.steps(6, "x.oxx.oxx.oxx.ox");
			w.steps(7, ".............xxx").cond(7, 13, ratioCond(2, 2)).cond(7, 14, COND_FILL).cond(7, 15, COND_FILL);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.25f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.25f}});
		} break;
		case kPercKitFirst + 3: {  // ORCHESTRA
			// TUNE = 0.5 + degree / 20 for the timpani (in Core's key).
			w.sound(0, "TIMPANI", P(perc::TIMPANI), 0.66f, 0.5f);
			w.fx(0, {{TF_VERB, 0.3f}, {TF_PAMT, 1.f}});
			w.sound(1, "BASS DR", P(perc::CONCERT_BD), 0.64f, 0.46f);
			w.fx(1, {{TF_VERB, 0.35f}});
			w.sound(2, "SNARE", P(perc::AK_SNARE), 0.5f, 0.56f, {{TP_C2, 0.15f}, {TP_X1, 0.8f}});
			w.fx(2, {{TF_VERB, 0.3f}});
			w.sound(3, "TRIANGLE", P(perc::TRIANGLE), 0.6f, 0.7f);
			w.fx(3, {{TF_PAMT, 1.f}, {TF_VERB, 0.3f}});
			w.sound(4, "CRASH", P(perc::CRASH), 0.42f, 0.36f, {{TP_DECAY, 0.7f}});
			w.fx(4, {{TF_PAMT, 1.f}, {TF_VERB, 0.35f}});
			w.sound(5, "GONG", P(perc::GONG), 0.5f, 0.6f);
			w.fx(5, {{TF_VERB, 0.35f}, {TF_PAMT, 1.f}});
			w.sound(6, "TAMTAM", P(perc::TAMTAM), 0.5f, 0.4f, {{TP_DECAY, 0.7f}});
			w.fx(6, {{TF_VERB, 0.35f}, {TF_PAMT, 1.f}});
			w.sound(7, "TAIKO", P(perc::TAIKO), 0.64f, 0.52f);
			w.fx(7, {{TF_VERB, 0.3f}});
			w.alt(0, {{TP_TUNE, 0.7f}});  // the fifth above (four degrees)
			w.alt(7, {{TP_C2, 1.f}});     // the rim
			w.steps(0, "X.......x...x...X.......x.o.x.o.").lock(0, 12, TP_TUNE, 0.7f).lock(0, 28, TP_TUNE, 0.7f).lock(0, 30, TP_TUNE, 0.7f);
			w.steps(1, "X...............X...............");
			w.steps(2, "............xxxx").cond(2, 12, ratioCond(2, 2)).cond(2, 13, COND_FILL).cond(2, 14, COND_FILL).cond(2, 15, COND_FILL)
			    .ratchet(2, 12, 3).ratchet(2, 13, 4).ratchet(2, 14, 4).ratchet(2, 15, 6);
			w.steps(3, "....x.......o...").probBelow(3, 64, 60);
			w.steps(4, "X...............................................................").cond(4, 0, ratioCond(1, 2));
			w.steps(5, "................................X...............................").cond(5, 32, ratioCond(1, 2));
			w.steps(6, "X...............................................................").cond(6, 0, ratioCond(1, 4));
			w.steps(7, "x..x..x...x.x...").probBelow(7, 100, 85);
			w.machine({{M_VERB_SIZE, 0.7f}, {M_VERB_TONE, 0.45f}, {M_VERB_LEVEL, 0.6f}, {M_GLUE, 0.2f}});
		} break;
		case kPercKitFirst + 4: {  // WORLD
			w.sound(0, "KICK", P(perc::AK_KICK), 0.82f, 0.5f, {{TP_C1, 0.4f}});
			w.sound(1, "DHOL", P(perc::DHOL), 0.64f, 0.44f);
			w.fx(1, {{TF_VERB, 0.12f}});
			w.sound(2, "SHEKERE", P(perc::SHEKERE), 0.42f, 0.64f);
			w.sound(3, "TALKING", P(perc::TALKING), 0.6f, 0.36f);
			w.fx(3, {{TF_PAMT, 1.f}, {TF_VERB, 0.15f}});
			w.sound(4, "AGOGO", P(perc::AGOGO), 0.34f, 0.7f);
			w.sound(5, "MRIDANGM", P(perc::MRIDANGAM), 0.56f, 0.58f);
			w.sound(6, "CHIMES", P(perc::CHIMES), 0.32f, 0.3f);
			w.fx(6, {{TF_VERB, 0.3f}});
			w.sound(7, "CUICA", P(perc::CUICA), 0.42f, 0.66f);
			w.fx(7, {{TF_ECHO, 0.25f}, {TF_PAMT, 1.f}});
			w.alt(1, {{TP_C2, 1.f}});
			w.alt(4, {{TP_C2, 1.f}});
			w.alt(5, {{TP_C2, 0.f}});
			w.steps(0, "X.....x...x.....");
			w.steps(1, "..x...x.x...x.x.").lock(1, 6, TP_C2, 1.f).lock(1, 14, TP_C2, 1.f);
			w.steps(2, "xoxoxoxoxoxoxoxo").late(2, 3);
			w.steps(3, "...x......x..x..").lock(3, 13, TP_C1, 0.6f);
			w.steps(4, "x.x..x.x..x.x...");
			w.steps(5, "..o.x..o..o.x..o").probBelow(5, 64, 75);
			w.steps(6, "X...............................................................").cond(6, 0, ratioCond(1, 2));
			w.steps(7, "......x.......x.........x.....x.").prob(7, 30, 50);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.25f}});
		} break;
	}
}

}  // namespace foret
