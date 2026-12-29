#pragma once
// FORÊT — the factory kits of the third PERCUSSION block (lot v2 moteurs,
// 2026-11-23), after the 41 of Kits.hpp, KitsPerc.hpp and KitsPerc2.hpp (the
// numbers saved in patches keep their kit). Included by Kits.hpp after
// KitsPerc2.hpp; factoryKit() hands them over from kPerc3KitFirst on.
//   FREETEK   free party tekno / hardtek at 175: the MBase's kick, hard and
//             short (its DRIVE on the pressure), the 909's open hat on the
//             off-beat, the SDS-V's tick for a snare, blips and zaps rolling
//             in sixteenths and thirty-seconds, a Syncussion laser at the end
//             of the phrase (TECHNO's page)
//   DFAM      a DFAM played as Moog meant it: one track of plain hits that the
//             voice's own 8-step sequencer turns into a line (SEQ, PATTERN),
//             a second DFAM an octave down on the beat, a kick, a hat, a
//             clap, a blip (BREAKS/DNB's page, beside ELECTRO: TECHNO's is full)
namespace foret {

constexpr int kPerc3KitFirst = 41;
constexpr int kPerc3Kits = 2;

inline void perc3Kit(int index, KitWriter& w) {
	using namespace lib;
	auto P = [](int k) { return percInstrument(k); };
	switch (index) {
		default:
		case kPerc3KitFirst: {  // FREETEK
			w.sound(0, "KICK", P(perc::MBASE), 0.84f, 0.5f, {{TP_DECAY, 0.3f}, {TP_C1, 0.45f}, {TP_C2, 0.65f}});
			w.fx(0, {{TF_PAMT, 0.6f}});
			w.sound(1, "TICK", P(perc::SDSV), 0.56f, 0.5f, {{TP_DECAY, 0.3f}, {TP_C1, 0.55f}, {TP_C2, 0.4f}});
			w.fx(1, {{TF_VERB, 0.2f}});
			w.sound(2, "OPEN", P(perc::H909_OH), 0.4f, 0.6f, {{TP_DECAY, 0.02f}});
			w.fx(2, {{TF_PAMT, 1.f}});
			w.sound(3, "BLIP", P(perc::BLIP), 0.36f, 0.32f, {{TP_DECAY, 0.25f}, {TP_TUNE, 0.6f}});
			w.fx(3, {{TF_ECHO, 0.2f}, {TF_PAMT, 1.f}});
			w.sound(4, "ZAP", P(perc::ZAP), 0.36f, 0.68f, {{TP_DECAY, 0.3f}, {TP_C2, 0.6f}});
			w.fx(4, {{TF_PAMT, 1.f}});
			w.sound(5, "LASER", P(perc::SYNCUSS), 0.42f, 0.4f, {{TP_DECAY, 0.55f}, {TP_C2, 0.05f}, {TP_X1, 0.6f}});
			w.fx(5, {{TF_ECHO, 0.3f}, {TF_PAMT, 1.f}});
			w.sound(6, "HAT", P(perc::H909_CH), 0.36f, 0.56f);
			w.sound(7, "CLAP", I909_CP, 0.5f, 0.5f, {{TP_DECAY, 0.45f}});
			w.fx(7, {{TF_VERB, 0.25f}});
			w.alt(0, {{TP_C1, 0.9f}});    // the kick driven
			w.alt(3, {{TP_C2, 1.f}});     // the blip jumps an octave
			w.steps(0, "X...X...X...X...");
			w.steps(1, "....x.......x..o").probBelow(1, 64, 60);
			w.steps(2, "..x...x...x...x.");
			w.steps(3, "x.oxo.x.oxo.x.ox").probBelow(3, 64, 70).ratchet(3, 15, 2);
			w.steps(4, "...x.....x....x.").probBelow(4, 100, 75);
			w.steps(5, "..............................x.").cond(5, 30, ratioCond(2, 2));
			w.steps(6, "xoxoxoxoxoxoxoxo").probBelow(6, 64, 85);
			w.steps(7, "............x...").cond(7, 12, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.45f}});
		} break;
		case kPerc3KitFirst + 1: {  // DFAM
			w.sound(0, "KICK", I909_BD, 0.8f, 0.5f, {{TP_DECAY, 0.4f}});
			w.sound(1, "DFAM", P(perc::DFAM), 0.6f, 0.46f,
			        {{TP_DECAY, 0.35f}, {TP_C2, 0.5f}, {TP_X3, 0.55f}, {TP_X4, 0.35f}, {TP_X5, 0.7f}, {TP_X6, 0.2f}});
			w.fx(1, {{TF_ECHO, 0.15f}, {TF_PAMT, 1.f}});
			w.sound(2, "DFAM LO", P(perc::DFAM), 0.5f, 0.54f, {{TP_TUNE, 0.25f}, {TP_DECAY, 0.4f}, {TP_C2, 0.35f}, {TP_X1, 0.25f}, {TP_X4, 0.6f}});
			w.sound(3, "HAT", P(perc::H909_CH), 0.38f, 0.6f);
			w.sound(4, "CLAP", I909_CP, 0.5f, 0.5f, {{TP_DECAY, 0.4f}});
			w.fx(4, {{TF_VERB, 0.25f}});
			w.sound(5, "BLIP", P(perc::BLIP), 0.3f, 0.36f, {{TP_DECAY, 0.2f}});
			w.fx(5, {{TF_ECHO, 0.25f}});
			w.sound(6, "OPEN", P(perc::H909_OH), 0.34f, 0.64f, {{TP_DECAY, 0.f}});
			w.sound(7, "SYNCUSS", P(perc::SYNCUSS), 0.36f, 0.4f, {{TP_C2, 0.9f}, {TP_DECAY, 0.4f}});
			w.fx(7, {{TF_PAMT, 1.f}});
			w.alt(1, {{TP_X6, 0.6f}});  // another row of the sequencer
			w.steps(0, "X...X...X...X...");
			w.steps(1, "xxxxxxxx");  // eight plain hits: the DFAM's own sequence plays them
			w.steps(2, "x.......x.....x.");
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "....x.......x...");
			w.steps(5, "...x......x....x").probBelow(5, 100, 60);
			w.steps(6, "..............x.").cond(6, 14, ratioCond(2, 2));
			w.steps(7, "...............................x").cond(7, 31, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.35f}});
		} break;
	}
}

}  // namespace foret
