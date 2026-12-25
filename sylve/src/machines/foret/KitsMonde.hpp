#pragma once
// FORÊT — the kits of the percussion of the world (lot 2512, 2026-12-25; monde/), one a part of the
// world, their patterns ours after the usual ways of playing. Included by Kits.hpp after KitsBoites.hpp;
// factoryKit() hands them over from kMondeKitFirst on. Browse > WORLD.
//   INDIA     the tabla speaks a keherwa, one bol a step (its BOL locked), ankle bells, manjira, gopichand
//   AFRICA    dunun and bell in twelve under the djembe, a balafon in the key
//   DESERT    the gnawa's krakebs at a gallop, darbuka, bendir, riqq, a low string
//   CAPOEIRA  the berimbau (tchi tchi dong, din), pandeiro, surdo, repique, tamborim
//   CARIBE    timbales' bell, congas, guiro, guira, a steel pan in the key
//   TAIKO     the great drum and the shime, atarigane, temple blocks, an opera gong, bamboo
//   BRUSHES   the swish round the head, the tap, the ride: slow jazz
namespace foret {

constexpr int kMondeKitFirst = 68;
constexpr int kMondeKits = 7;

inline void mondeKit(int index, KitWriter& w) {
	using namespace monde;
	auto P = [](int k) { return percInstrument(k); };
	auto M = [](int k) { return percInstrument(perc::kWorldKind + k); };
	auto A = [](int k) { return acousticInstrument(k); };
	// A stroke chosen by CTRL 2, place `s` of `n`.
	auto at = [](int s, int n) { return (static_cast<float>(s) + 0.5f) / static_cast<float>(n); };
	auto say = [&](int t, const char* s, int n) {  // a digit a step: the stroke locked there
		for (int i = 0; s[i]; i++)
			if (s[i] != '.')
				w.lock(t, i, TP_C2, at(s[i] - '0', n));
	};
	switch (index) {
		default:
		case kMondeKitFirst:  // INDIA
			w.sound(0, "KICK", lib::I808_BD, 0.8f, 0.5f, {{TP_DECAY, 0.4f}, {TP_C1, 0.3f}});
			w.sound(1, "TABLA", M(TABLA), 0.95f, 0.46f);
			w.fx(1, {{TF_PAMT, 1.f}, {TF_VERB, 0.18f}});
			w.sound(2, "GHUNGROO", M(GHUNGROO), 0.36f, 0.62f);
			w.sound(3, "MANJIRA", M(SAGAT), 0.32f, 0.7f, {{TP_TUNE, 0.3f}, {TP_X1, 0.7f}});
			w.fx(3, {{TF_PAMT, 1.f}, {TF_ECHO, 0.25f}, {TF_VERB, 0.3f}});
			w.sound(4, "GHATAM", M(GHATAM), 0.48f, 0.34f);
			w.fx(4, {{TF_VERB, 0.15f}});
			w.sound(5, "GOPI", M(GOPICHAND), 0.42f, 0.4f);
			w.fx(5, {{TF_PAMT, 1.f}, {TF_ECHO, 0.35f}, {TF_VERB, 0.25f}});
			w.sound(6, "TUN", M(TABLA), 0.6f, 0.6f, {{TP_TUNE, 0.79f}, {TP_C2, 0.3125f}});
			w.fx(6, {{TF_ECHO, 0.4f}, {TF_VERB, 0.25f}});
			w.sound(7, "BOWL", A(acoustic::BOWL), 0.32f, 0.5f);
			w.fx(7, {{TF_VERB, 0.45f}});
			w.alt(1, {{TP_C2, at(4, 8)}, {TP_X1, 1.f}});
			w.alt(3, {{TP_C2, 1.f}});
			w.alt(4, {{TP_C2, 0.f}});
			w.alt(5, {{TP_C2, 0.9f}});
			w.steps(0, "X.......x.......");
			w.steps(1, "X.x.x.o.x.x.X.oo");
			say(1, "6.4.0.3.0.5.7.33", 8);
			w.steps(2, "x...o...x...o...").probBelow(2, 64, 80);
			w.steps(3, "x.......x.......");
			w.steps(4, "..o..x....o..x.x").probBelow(4, 100, 75);
			w.steps(5, "x...............................").cond(5, 0, ratioCond(1, 2));
			w.steps(6, "......x....x....").probBelow(6, 100, 45);
			w.steps(7, "x...............................................................");
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.6f}, {M_GLUE, 0.15f}});
			break;
		case kMondeKitFirst + 1:  // AFRICA: twelve steps against the sixteen of the djembe
			w.sound(0, "DUNDUN", M(DUNUN), 0.84f, 0.5f, {{TP_TUNE, 0.36f}, {TP_X1, 0.f}});
			w.sound(1, "SANGBAN", M(DUNUN), 0.56f, 0.38f, {{TP_TUNE, 0.66f}, {TP_X1, 0.45f}});
			w.sound(2, "DJEMBE", A(acoustic::DJEMBE), 0.58f, 0.6f);
			w.fx(2, {{TF_VERB, 0.1f}});
			w.sound(3, "SHEKERE", P(perc::SHEKERE), 0.38f, 0.66f);
			w.sound(4, "BALAFON", M(BALAFON), 0.44f, 0.34f);
			w.fx(4, {{TF_VERB, 0.15f}});
			w.sound(5, "BALAFON2", M(BALAFON), 0.38f, 0.7f, {{TP_TUNE, 0.75f}});
			w.fx(5, {{TF_ECHO, 0.25f}});
			w.sound(6, "CAXIXI", M(CAXIXI), 0.36f, 0.42f);
			w.sound(7, "UDU", A(acoustic::UDU), 0.48f, 0.54f);
			w.alt(1, {{TP_C2, 1.f}});
			w.alt(2, {{TP_C2, 1.f}});
			w.alt(4, {{TP_TUNE, 0.6f}});
			w.steps(0, "X.....X..x..").on(0, 9, 90);
			w.steps(1, "x.xx.xx.xx.x").probBelow(1, 100, 95);
			w.steps(2, "x..xo.xxx..xo.xx");
			say(2, "0..14.022..14.02", 5);
			w.steps(3, "x.oxxox.oxxo");
			w.steps(4, "x..x.x..x.x.").lock(4, 3, TP_TUNE, 0.6f).lock(4, 5, TP_TUNE, 0.55f).lock(4, 8, TP_TUNE, 0.45f).lock(4, 10, TP_TUNE, 0.55f);
			w.steps(5, "..x.x...x..x....").probBelow(5, 100, 60).lock(5, 4, TP_TUNE, 0.8f).lock(5, 8, TP_TUNE, 0.7f);
			w.steps(6, "x.ox.ox.ox.o");
			w.steps(7, "......x....x....").probBelow(7, 100, 70);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.25f}});
			break;
		case kMondeKitFirst + 2:  // DESERT
			w.sound(0, "TBEL", M(DUNUN), 0.86f, 0.5f, {{TP_TUNE, 0.4f}, {TP_X1, 0.f}, {TP_X3, 0.8f}, {TP_DECAY, 0.4f}});
			w.sound(1, "DARBUKA", A(acoustic::DRB_TEK), 0.52f, 0.42f);
			w.sound(2, "KRAKEB", M(KRAKEB), 0.38f, 0.66f, {{TP_X1, 0.35f}});
			w.sound(3, "SAGAT", M(SAGAT), 0.3f, 0.34f);
			w.fx(3, {{TF_PAMT, 1.f}, {TF_VERB, 0.2f}});
			w.sound(4, "BENDIR", A(acoustic::BENDIR), 0.56f, 0.56f);
			w.sound(5, "KA", A(acoustic::DRB_KA), 0.4f, 0.4f);
			w.sound(6, "RIQQ", A(acoustic::RIQQ), 0.38f, 0.6f);
			w.sound(7, "SINTIR", M(GOPICHAND), 0.5f, 0.5f, {{TP_TUNE, 0.25f}, {TP_DECAY, 0.35f}, {TP_C2, 0.5f}, {TP_X1, 0.7f}, {TP_X2, 1.f}});
			w.fx(7, {{TF_PAMT, 0.5f}});
			w.alt(2, {{TP_C2, 0.6f}});
			w.alt(3, {{TP_C2, 1.f}});
			w.steps(0, "X.....x.X.......");
			w.steps(1, "..x.x...x..xx...").on(1, 15, 64);
			w.steps(2, "x.xxx.xxx.xxx.xx");
			w.steps(3, "x...x...x...x...").lock(3, 4, TP_C2, 1.f).lock(3, 12, TP_C2, 1.f);
			w.steps(4, "x.....o.x...o...");
			w.steps(5, ".o.o.o.o.o.o.o.o").probBelow(5, 64, 65);
			w.steps(6, "..x...x...x...xo").probBelow(6, 64, 60);
			w.steps(7, "x..x..x...x.x...").lock(7, 6, TP_TUNE, 0.35f).lock(7, 10, TP_TUNE, 0.3f).lock(7, 12, TP_TUNE, 0.2f);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.25f}});
			break;
		case kMondeKitFirst + 3:  // CAPOEIRA
			w.sound(0, "SURDO", P(perc::SURDO), 0.86f, 0.5f);
			w.sound(1, "BERIMBAU", M(BERIMBAU), 0.6f, 0.44f);
			w.fx(1, {{TF_PAMT, 1.f}, {TF_VERB, 0.15f}});
			w.sound(2, "CAXIXI", M(CAXIXI), 0.36f, 0.6f, {{TP_X2, 0.5f}});
			w.sound(3, "PANDEIRO", P(perc::PANDEIRO), 0.5f, 0.36f);
			w.sound(4, "REPIQUE", M(REPIQUE), 0.46f, 0.64f);
			w.sound(5, "TAMBORIM", M(TAMBORIM), 0.38f, 0.3f);
			w.sound(6, "AGOGO", P(perc::AGOGO), 0.32f, 0.7f);
			w.sound(7, "ATABAQUE", P(perc::CONGA), 0.52f, 0.54f, {{TP_TUNE, 0.4f}});
			w.alt(1, {{TP_C2, at(2, 3)}});
			w.alt(4, {{TP_C2, at(3, 4)}});
			w.alt(6, {{TP_C2, 1.f}});
			w.steps(0, "o.......X.....x.");
			w.steps(1, "x.x.X...X...o...");
			say(1, "1.1.0...2...0...", 3);
			w.steps(2, "x.o.x.o.x.o.x.o.");
			w.steps(3, "x.oxx.oxx.oxx.ox");
			w.steps(4, "x..x..x...xxx.x.").probBelow(4, 100, 80);
			say(4, "0..0..2...003.0.", 4);
			w.steps(5, "x.xx.x.xx.x.xx.x").lock(5, 3, TP_C2, 1.f).lock(5, 8, TP_C2, 1.f).lock(5, 13, TP_C2, 1.f);
			w.steps(6, "x.x.x..x.x.x..x.").lock(6, 4, TP_C2, 1.f).lock(6, 7, TP_C2, 1.f).lock(6, 14, TP_C2, 1.f);
			w.steps(7, "....x..xx...x..x").probBelow(7, 100, 85);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.25f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.25f}});
			break;
		case kMondeKitFirst + 4:  // CARIBE
			w.sound(0, "KICK", P(perc::AK_KICK), 0.86f, 0.5f);
			w.sound(1, "CONGA", P(perc::CONGA), 0.56f, 0.4f);
			w.sound(2, "GUIRO", M(GUIRO), 0.36f, 0.64f);
			w.sound(3, "COWBELL", M(CENCERRO), 0.42f, 0.6f);
			w.sound(4, "STEELPAN", M(STEELPAN), 0.46f, 0.38f);
			w.fx(4, {{TF_VERB, 0.2f}, {TF_ECHO, 0.15f}});
			w.sound(5, "GUIRA", M(GUIRA), 0.3f, 0.7f, {{TP_DECAY, 0.12f}});
			w.sound(6, "TIMBALE", P(perc::TIMBALE), 0.5f, 0.56f);
			w.sound(7, "PAN 2", M(STEELPAN), 0.36f, 0.66f, {{TP_TUNE, 0.8f}, {TP_DECAY, 0.35f}});
			w.fx(7, {{TF_ECHO, 0.3f}});
			w.alt(1, {{TP_C2, 1.f}});
			w.alt(3, {{TP_C2, 0.f}});
			w.alt(6, {{TP_C2, 0.5f}});
			w.steps(0, "X...x...X...x...");
			w.steps(1, "..o...xx..o...xx").lock(1, 2, TP_C2, 1.f).lock(1, 10, TP_C2, 1.f);
			w.steps(2, "x...x.x.x...x.x.");
			say(2, "0...1.1.0...1.1.", 3);
			w.steps(3, "x...x.o.x...x.o.").lock(3, 6, TP_C2, 0.1f).lock(3, 14, TP_C2, 0.1f);
			w.steps(4, "x..x..x...x.x...").lock(4, 3, TP_TUNE, 0.6f).lock(4, 6, TP_TUNE, 0.7f).lock(4, 10, TP_TUNE, 0.6f).lock(4, 12, TP_TUNE, 0.55f);
			w.steps(5, "x.xxx.xxx.xxx.xx").probBelow(5, 100, 90);
			w.steps(6, "......x......xx.").cond(6, 13, ratioCond(2, 2)).cond(6, 14, ratioCond(2, 2));
			w.steps(7, "..x....x..x.....").probBelow(7, 100, 50).lock(7, 7, TP_TUNE, 0.7f);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.25f}});
			break;
		case kMondeKitFirst + 5:  // TAIKO
			w.sound(0, "ODAIKO", P(perc::TAIKO), 0.88f, 0.5f, {{TP_TUNE, 0.4f}, {TP_DECAY, 0.6f}});
			w.fx(0, {{TF_VERB, 0.12f}});
			w.sound(1, "SHIME", M(SHIME), 0.48f, 0.42f);
			w.sound(2, "KANE", M(KANE), 0.32f, 0.64f);
			w.sound(3, "BLOCKS", M(TEMPLE), 0.42f, 0.36f);
			w.fx(3, {{TF_VERB, 0.15f}});
			w.sound(4, "LUO", M(OPERA_GONG), 0.36f, 0.58f);
			w.fx(4, {{TF_PAMT, 1.f}, {TF_VERB, 0.25f}});
			w.sound(5, "BAMBOO", M(ANGKLUNG), 0.34f, 0.68f);
			w.fx(5, {{TF_VERB, 0.2f}});
			w.sound(6, "FALL", M(RAINSTICK), 0.28f, 0.5f);
			w.fx(6, {{TF_VERB, 0.3f}});
			w.sound(7, "KA", P(perc::TAIKO), 0.44f, 0.56f, {{TP_C2, 1.f}});
			w.alt(1, {{TP_X2, 0.5f}});
			w.alt(2, {{TP_C2, at(1, 3)}});
			w.alt(4, {{TP_C2, 0.f}});
			w.steps(0, "X.....x.X..x....");
			w.steps(1, "x.oox.oox.oox.xx");
			w.steps(2, "x..xx.x.x..xx.x.");
			say(2, "0..11.1.0..11.1.", 3);
			w.steps(3, "..x...x..x....x.").probBelow(3, 100, 75);
			say(3, "..2...3..1....4.", 5);
			w.steps(4, "x...............................").cond(4, 0, ratioCond(1, 2));
			w.steps(5, "............x...").cond(5, 12, ratioCond(2, 2));
			w.steps(6, "x...............................................................").cond(6, 0, ratioCond(1, 2));
			w.steps(7, "....x.......x.xx");
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.6f}, {M_GLUE, 0.3f}});
			break;
		case kMondeKitFirst + 6:  // BRUSHES
			w.sound(0, "KICK", P(perc::AK_KICK), 0.68f, 0.5f, {{TP_C1, 0.1f}, {TP_C2, 0.2f}});
			w.sound(1, "SWISH", M(BRUSHES), 0.52f, 0.46f, {{TP_C2, at(1, 4)}, {TP_DECAY, 0.62f}});
			w.fx(1, {{TF_PAMT, 1.f}, {TF_VERB, 0.12f}});
			w.sound(2, "TAP", P(perc::AK_BRUSH), 0.52f, 0.54f);
			w.fx(2, {{TF_VERB, 0.12f}});
			w.sound(3, "RIDE", P(perc::RIDE), 0.42f, 0.36f, {{TP_DECAY, 0.55f}});
			w.fx(3, {{TF_PAMT, 1.f}});
			w.sound(4, "PEDAL", P(perc::HAT_PEDAL), 0.46f, 0.64f);
			w.sound(5, "FAN", M(BRUSHES), 0.42f, 0.6f, {{TP_C2, at(3, 4)}, {TP_DECAY, 0.4f}});
			w.sound(6, "BLOCKS", M(TEMPLE), 0.32f, 0.3f);
			w.fx(6, {{TF_VERB, 0.2f}});
			w.sound(7, "FLEXATON", M(FLEXATONE), 0.24f, 0.7f, {{TP_DECAY, 0.4f}});
			w.fx(7, {{TF_PAMT, 1.f}, {TF_VERB, 0.3f}});
			w.alt(1, {{TP_C2, at(2, 4)}});
			w.alt(3, {{TP_C2, 1.f}});
			w.steps(0, "o.......o.......").probBelow(0, 64, 70);
			w.steps(1, "x.......x.......");
			w.steps(2, "....x..-....x..o").probBelow(2, 64, 60);
			w.steps(3, "x...x..xx...x..x");
			w.micro(3, 7, -8).micro(3, 15, -8).micro(2, 7, -8).micro(2, 15, -8);  // the triplet swing, as the JAZZ kit
			w.steps(4, "....x.......x...");
			w.steps(5, "..............x.").cond(5, 14, ratioCond(2, 2));
			w.steps(6, "..........x..x..").probBelow(6, 100, 30);
			say(6, "..........3..1..", 5);
			w.steps(7, "................................................x...............").cond(7, 48, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.2f}, {M_VERB_SIZE, 0.35f}, {M_TAPE, 0.2f}, {M_GLUE, 0.2f}});
			break;
	}
}

}  // namespace foret
