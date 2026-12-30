#pragma once
// FORÊT — the factory kits of the second PERCUSSION block (reanalysis 3,
// 2026-11-19), after the 37 of Kits.hpp and KitsPerc.hpp (the numbers saved
// in patches keep their kit). Included by Kits.hpp after KitsPerc.hpp;
// factoryKit() hands them over from kPerc2KitFirst on.
//   HARDSTYL  hardstyle at 150: the hard kick with its tonal tail in Core's
//             key (its drive on the pressure), the clap, an off-beat hat, a
//             ride, a reverse-ish crash every four bars (TECHNO's page)
//   BAZAAR    bhangra and the Middle East at 100: the dholak (its palm bend),
//             the daf's dum and bak with its rings, the tar, the dhol, a
//             darbouka, chimes (PSY CHILL's page, beside WORLD)
//   BATUCADA  samba at 104: the surdo's 2 and 4, the pandeiro, the agogô,
//             the samba whistle's calls, the cuíca, the vibraslap at the ends
//             of phrases, a tamborim of timbale shell (HOUSE's page)
//   TURNTBL   boom bap at 90 with a turntable: a dusty kick and snare, the
//             hat swung, and two scratch tracks (a baby and a chirp; their
//             MOTION and FADER on the pressure) (HIPHOP/LOFI's page)
namespace foret {

constexpr int kPerc2KitFirst = 37;
constexpr int kPerc2Kits = 4;

inline void perc2Kit(int index, KitWriter& w) {
	using namespace lib;
	auto P = [](int k) { return percInstrument(k); };
	switch (index) {
		default:
		case kPerc2KitFirst: {  // HARDSTYL
			w.sound(0, "KICK", P(perc::HARDTAIL), 0.84f, 0.5f, {{TP_DECAY, 0.45f}});
			w.fx(0, {{TF_PAMT, 0.6f}});
			w.sound(1, "CLAP", I909_CP, 0.62f, 0.5f, {{TP_DECAY, 0.55f}});
			w.fx(1, {{TF_VERB, 0.25f}});
			w.sound(2, "HAT", P(perc::H909_OH), 0.42f, 0.62f, {{TP_DECAY, 0.f}});
			w.fx(2, {{TF_PAMT, 1.f}});
			w.sound(3, "RIDE", P(perc::H909_RIDE), 0.34f, 0.36f);
			w.sound(4, "CRASH", P(perc::H909_CRASH), 0.36f, 0.44f, {{TP_DECAY, 0.6f}});
			w.fx(4, {{TF_VERB, 0.3f}});
			w.sound(5, "SNARE", I909_SD, 0.5f, 0.56f, {{TP_C2, 0.7f}});
			w.fx(5, {{TF_VERB, 0.2f}});
			w.sound(6, "TOM", P(perc::SIMMONS), 0.46f, 0.3f, {{TP_C2, 0.8f}});
			w.fx(6, {{TF_ECHO, 0.25f}});
			w.sound(7, "CH", I909_RS, 0.32f, 0.7f);
			w.alt(0, {{TP_TUNE, 0.6f}});  // the tail two degrees up
			w.alt(2, {{TP_C1, 0.f}});     // the hat open
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x...");
			w.steps(2, "..x...x...x...x.");
			w.steps(3, "x.x.x.x.x.x.x.x.").probBelow(3, 100, 80);
			w.steps(4, "X...............................................................").cond(4, 0, ratioCond(1, 4));
			w.steps(5, "............xxxx").cond(5, 12, ratioCond(4, 4)).cond(5, 13, COND_FILL).cond(5, 14, COND_FILL).cond(5, 15, COND_FILL).ratchet(5, 15, 3);  // the roll: its first hit every four bars, the rest on FILL
			w.steps(6, "..............x.").cond(6, 14, ratioCond(2, 2));
			w.steps(7, "...x..x....x..x.").probBelow(7, 100, 60);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.4f}});
		} break;
		case kPerc2KitFirst + 1: {  // BAZAAR
			w.sound(0, "DHOLAK", P(perc::DHOLAK), 0.72f, 0.46f, {{TP_C2, 0.15f}});
			w.fx(0, {{TF_PAMT, 1.f}, {TF_VERB, 0.12f}});
			w.sound(1, "DHOL NA", P(perc::DHOLAK), 0.56f, 0.56f, {{TP_C2, 0.9f}});
			w.sound(2, "DAF", P(perc::DAF), 0.66f, 0.4f, {{TP_C2, 0.15f}});
			w.fx(2, {{TF_VERB, 0.15f}});
			w.sound(3, "DAF BAK", P(perc::DAF), 0.52f, 0.62f, {{TP_C2, 0.9f}});
			w.sound(4, "TAR", P(perc::TAR), 0.56f, 0.34f, {{TP_C2, 0.7f}});
			w.sound(5, "DHOL", P(perc::DHOL), 0.6f, 0.5f, {{TP_C2, 0.2f}});
			w.sound(6, "TEK", acousticInstrument(acoustic::DRB_TEK), 0.42f, 0.7f);
			w.sound(7, "CHIMES", P(perc::CHIMES), 0.3f, 0.3f);
			w.fx(7, {{TF_VERB, 0.3f}});
			w.alt(0, {{TP_C1, 0.7f}});  // the palm presses: the bass rises
			w.alt(2, {{TP_C2, 0.6f}});
			// Bhangra's chaal on the dholak and dhol, the daf's dum-tek-tek under it.
			w.steps(0, "X..x..x.X..x..x.").lock(0, 6, TP_C1, 0.6f).lock(0, 14, TP_C1, 0.6f);
			w.steps(1, "..x...x...x..xx.").probBelow(1, 100, 85);
			w.steps(2, "x.......x.......");
			w.steps(3, "....x.......x.x.");
			w.steps(4, "..o.x.o...o.x.o.").late(4, 2).probBelow(4, 64, 70);
			w.steps(5, "x.....x...x.....");
			w.steps(6, "xoxoxoxoxoxoxoxo").probBelow(6, 64, 60).late(6, 2);
			w.steps(7, "X...............................................................").cond(7, 0, ratioCond(1, 2));
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.25f}});
		} break;
		case kPerc2KitFirst + 2: {  // BATUCADA
			w.sound(0, "SURDO", P(perc::SURDO), 0.8f, 0.5f, {{TP_TUNE, 0.5f}});
			w.sound(1, "PANDEIRO", P(perc::PANDEIRO), 0.5f, 0.56f, {{TP_C2, 0.5f}});
			w.sound(2, "AGOGO", P(perc::AGOGO), 0.36f, 0.66f);
			w.sound(3, "WHISTLE", P(perc::WHISTLE), 0.34f, 0.4f, {{TP_DECAY, 0.3f}});
			w.fx(3, {{TF_PAMT, 1.f}, {TF_VERB, 0.2f}});
			w.sound(4, "CUICA", P(perc::CUICA), 0.42f, 0.34f);
			w.fx(4, {{TF_PAMT, 1.f}});
			w.sound(5, "VIBRA", P(perc::VIBRASLAP), 0.42f, 0.7f, {{TP_DECAY, 0.4f}});
			w.fx(5, {{TF_VERB, 0.2f}});
			w.sound(6, "TAMBORIM", P(perc::TIMBALE), 0.42f, 0.6f, {{TP_C2, 1.f}, {TP_TUNE, 0.7f}});
			w.sound(7, "CAIXA", P(perc::AK_SNARE), 0.4f, 0.44f, {{TP_C2, 0.3f}, {TP_X1, 0.9f}});
			w.alt(2, {{TP_C2, 1.f}});  // the high bell
			w.alt(3, {{TP_DECAY, 0.05f}});  // a short call
			w.alt(1, {{TP_C2, 1.f}});
			w.steps(0, "o...X...o...X...");
			w.steps(1, "xoxoxoxoxoxoxoxo").late(1, 2).probBelow(1, 64, 85);
			w.steps(2, "x.x..x.x..x.x...").lock(2, 2, TP_C2, 1.f).lock(2, 7, TP_C2, 1.f);
			w.steps(3, "X.X.X...........................X...X...X.X.....................").cond(3, 0, ratioCond(1, 2)).cond(3, 2, ratioCond(1, 2)).cond(3, 4, ratioCond(1, 2));
			w.steps(4, "...x......x..x..").prob(4, 13, 60);
			w.steps(5, "..............................X.").cond(5, 30, ratioCond(2, 2));
			w.steps(6, "x.xx.x.xx.xx.x.x").probBelow(6, 100, 85);
			w.steps(7, "-xx-x-xx-xx-x-xx").probBelow(7, 40, 70);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.25f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.3f}});
		} break;
		case kPerc2KitFirst + 3: {  // TURNTBL
			w.sound(0, "KICK", I909_BD, 0.84f, 0.5f, {{TP_TUNE, 0.4f}, {TP_DECAY, 0.45f}, {TP_C1, 0.3f}});
			w.fx(0, {{TF_CRUSH, 0.15f}});
			w.sound(1, "SNARE", P(perc::AK_SNARE), 0.66f, 0.52f, {{TP_C2, 0.8f}});
			w.fx(1, {{TF_VERB, 0.15f}, {TF_CRUSH, 0.1f}});
			w.sound(2, "HAT", P(perc::HAT_C), 0.44f, 0.62f);
			w.sound(3, "BABY", P(perc::SCRATCH), 0.5f, 0.4f, {{TP_DECAY, 0.45f}, {TP_C2, 0.f}});
			w.fx(3, {{TF_PAMT, 1.f}, {TF_ECHO, 0.15f}});
			w.sound(4, "CHIRP", P(perc::SCRATCH), 0.5f, 0.6f, {{TP_DECAY, 0.3f}, {TP_C2, 0.3f}, {TP_TUNE, 0.6f}});
			w.fx(4, {{TF_PAMT, 1.f}});
			w.sound(5, "RIM", P(perc::AK_XSTICK), 0.4f, 0.36f);
			w.sound(6, "OPEN", P(perc::HAT_O), 0.34f, 0.66f, {{TP_C1, 0.2f}});
			w.fx(6, {{TF_PAMT, 1.f}});
			w.sound(7, "CRASH", P(perc::CRASH), 0.32f, 0.4f);
			w.fx(7, {{TF_PAMT, 1.f}});
			w.alt(3, {{TP_C2, 0.8f}});  // a tear
			w.alt(4, {{TP_C2, 1.f}});   // a flare
			w.steps(0, "X.........x.....X......x..x.....");
			w.steps(1, "....X.......X.......X.......X..o").probBelow(1, 64, 60);
			w.steps(2, "x.x.x.x.x.x.xo..").late(2, 4);
			w.steps(3, "..............x...............x.").lock(3, 30, TP_C2, 0.8f).cond(3, 30, ratioCond(2, 2));
			w.steps(4, "......................x.x.......").cond(4, 22, ratioCond(2, 4)).cond(4, 24, ratioCond(2, 4));
			w.steps(5, "......x.......x.").probBelow(5, 100, 60);
			w.steps(6, "..............x.").cond(6, 14, ratioCond(2, 2));
			w.steps(7, "X...............................................................").cond(7, 0, ratioCond(1, 4));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.3f}, {M_TAPE, 0.25f}});
		} break;
	}
}

}  // namespace foret
