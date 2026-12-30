#pragma once
// FORÊT — the factory kits of the drum synthesizers (lot 0312, percus,
// 2026-12-04), after the 52 of before (the numbers saved in patches keep their
// kit). Included by Kits.hpp after KitsRythme.hpp; factoryKit() hands them
// over from kSdsKitFirst on.
//   SIMMONS   the Simmons SDS-V as a kit: its bass drum, its snare, two of its
//             toms (the fills at the end of the bar), its tick, a Syncussion
//             sweeping up, a clap (HIPHOP/LOFI's page: electro; BREAKS/DNB's is full)
//   DRUMSYN   forest psy played on drum synthesizers alone: the SDS-V's kick,
//             a DFAM rolling between the kicks (its own 8 steps make the line,
//             the percussion that rolls), the Simmons tom in twelve against
//             the sixteen, a Syncussion laser every two bars, the 909's hats
//             (PSY CHILL's page: FOREST PSY's is full)
namespace foret {

constexpr int kSdsKitFirst = 52;
constexpr int kSdsKits = 2;

inline void sdsKit(int index, KitWriter& w) {
	using namespace lib;
	auto P = [](int k) { return percInstrument(k); };
	switch (index) {
		default:
		case kSdsKitFirst: {  // SIMMONS
			w.sound(0, "KICK", P(perc::SDS_KICK), 0.84f, 0.5f, {{TP_DECAY, 0.45f}, {TP_C1, 0.1f}, {TP_C2, 0.5f}, {TP_X1, 0.6f}});
			w.sound(1, "SNARE", P(perc::SDS_SNARE), 0.6f, 0.5f, {{TP_DECAY, 0.4f}, {TP_C1, 0.6f}, {TP_C2, 0.45f}, {TP_X1, 0.6f}});
			w.fx(1, {{TF_VERB, 0.3f}, {TF_PAMT, 1.f}});
			w.sound(2, "HAT", P(perc::H909_CH), 0.36f, 0.6f);
			w.sound(3, "TOM HI", P(perc::SIMMONS), 0.5f, 0.35f, {{TP_TUNE, 0.72f}, {TP_C2, 0.75f}});
			w.fx(3, {{TF_VERB, 0.2f}});
			w.sound(4, "TOM LO", P(perc::SIMMONS), 0.54f, 0.65f, {{TP_TUNE, 0.3f}, {TP_C2, 0.8f}});
			w.fx(4, {{TF_VERB, 0.2f}});
			w.sound(5, "TICK", P(perc::SDSV), 0.4f, 0.42f, {{TP_DECAY, 0.25f}});
			w.fx(5, {{TF_ECHO, 0.2f}});
			w.sound(6, "SYNCUSS", P(perc::SYNCUSS), 0.38f, 0.58f, {{TP_C2, 0.9f}, {TP_DECAY, 0.45f}});
			w.fx(6, {{TF_PAMT, 1.f}});
			w.sound(7, "CLAP", I808_CP, 0.5f, 0.5f);
			w.alt(1, {{TP_C2, 0.9f}});  // the snare bent hard
			w.alt(3, {{TP_TUNE, 0.85f}});
			w.steps(0, "X.....x...X..x..");
			w.steps(1, "....X.......X...");
			w.steps(2, "x.x.x.x.x.x.x.xo").probBelow(2, 64, 85);
			w.steps(3, "............x.x.").cond(3, 14, COND_FILL);  // the tom on 13 every bar, the second on a FILL
			w.steps(4, "..............xx").cond(4, 14, ratioCond(2, 2)).cond(4, 15, ratioCond(2, 2));
			w.steps(5, "...x......x....x").probBelow(5, 100, 70);
			w.steps(6, "...............................x").cond(6, 31, ratioCond(2, 2));
			w.steps(7, "....x.......x...").probBelow(7, 100, 40);
			w.machine({{M_ECHO_TIME, 4.f}, {M_ECHO_FBK, 0.3f}, {M_VERB_SIZE, 0.35f}, {M_GLUE, 0.3f}});
		} break;
		case kSdsKitFirst + 1: {  // DRUMSYN
			w.sound(0, "KICK", P(perc::SDS_KICK), 0.86f, 0.5f, {{TP_TUNE, 0.38f}, {TP_DECAY, 0.3f}, {TP_C1, 0.05f}, {TP_C2, 0.6f}, {TP_X1, 0.7f}});
			w.sound(1, "DFAM", P(perc::DFAM), 0.56f, 0.5f,
			        {{TP_TUNE, 0.3f}, {TP_DECAY, 0.22f}, {TP_C2, 0.35f}, {TP_X3, 0.4f}, {TP_X4, 0.25f}, {TP_X5, 0.5f}, {TP_X6, 0.3f}});
			w.fx(1, {{TF_PAMT, 1.f}});
			w.sound(2, "HAT C", P(perc::H909_CH), 0.38f, 0.58f, {{TP_C1, 0.6f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(3, "HAT O", P(perc::H909_OH), 0.4f, 0.42f, {{TP_DECAY, 0.02f}});
			w.fx(3, {{TF_PAMT, 1.f}});
			w.sound(4, "TOM", P(perc::SIMMONS), 0.44f, 0.3f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.35f}, {TP_C2, 0.8f}});
			w.fx(4, {{TF_ECHO, 0.25f}});
			w.sound(5, "SNARE", P(perc::SDS_SNARE), 0.46f, 0.55f, {{TP_DECAY, 0.3f}, {TP_C1, 0.75f}, {TP_X1, 0.75f}});
			w.fx(5, {{TF_VERB, 0.25f}});
			w.sound(6, "LASER", P(perc::SYNCUSS), 0.38f, 0.65f, {{TP_DECAY, 0.6f}, {TP_C2, 0.05f}, {TP_X1, 0.55f}});
			w.fx(6, {{TF_ECHO, 0.4f}, {TF_VERB, 0.25f}, {TF_PAMT, 1.f}});
			w.sound(7, "TICK", P(perc::SDSV), 0.34f, 0.4f, {{TP_DECAY, 0.2f}, {TP_TUNE, 0.7f}});
			w.fx(7, {{TF_ECHO, 0.3f}});
			w.alt(1, {{TP_X6, 0.7f}});  // another row of the DFAM's sequencer
			w.alt(4, {{TP_TUNE, 0.75f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, ".xxx.xxx.xxx.xxx").probBelow(1, 100, 92);  // rolling between the kicks
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 85);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "..x..x..x.x.").probBelow(4, 100, 80).ratchet(4, 11, 2);  // twelve against the sixteen
			w.steps(5, "............x...").cond(5, 12, ratioCond(2, 2));
			w.steps(6, "..............................x.").cond(6, 30, ratioCond(2, 2));
			w.steps(7, "...x......x..x..").probBelow(7, 100, 60);
			w.machine({{M_ECHO_TIME, 5.f}, {M_ECHO_FBK, 0.45f}, {M_ECHO_TONE, 0.4f}, {M_VERB_SIZE, 0.4f}, {M_GLUE, 0.25f}});
		} break;
	}
}

}  // namespace foret
