#pragma once
// FORÊT — the kits of the acid of the free party (lot 0812D, mental,
// 2026-12-08: ANALYSE_0712 SYNTHESE G1, Six ou Sept), after the 54 of before
// (the numbers saved in patches keep their kit). Included by Kits.hpp after
// KitsSds.hpp; factoryKit() hands them over from kMentalKitFirst on. GEN's
// MENTAL and ACIDCORE load them first (GenSound.hpp kStyleKits). In Browse,
// on HOUSE's page (HARD/PSY's is full).
//   MENTAL    acid mental at 190: the kick IS the bass: HARDTAIL (a clean punch,
//             then a sine in Core's key, its tail driven) held to the next beat,
//             crushed HARD; a punch on top for the click; tight 909 hats on the
//             sixteenths, the open hat off the beat, a rare clap, the toms
//             rolling late, the snare's roll on FILL, a zap in the echo
//   ACIDCORE  acidcore at 200: the tail shorter and harder (DIGITAL), a crushed
//             909 under it with a stomp before the bar, straight hats, the snare
//             on 4 and its pickups, rolls, the crash every four bars, metal
namespace foret {

constexpr int kMentalKitFirst = 54;
constexpr int kMentalKits = 2;

inline void mentalKit(int index, KitWriter& w) {
	using namespace lib;
	using namespace core::drive;
	auto P = [](int k) { return percInstrument(k); };
	auto V = [](const char* n) { return variantNamed(n); };
	switch (index) {
		default:
		case kMentalKitFirst: {  // MENTAL
			// The tail held near the next beat at 190 (DECAY 0.42: 0.28 s of 0.32), on the root.
			w.sound(0, "KICK", P(perc::HARDTAIL), 0.84f, 0.5f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.42f}, {TP_C1, 0.7f}, {TP_C2, 0.6f}});
			w.fx(0, {{TF_DRIVE, 0.25f}});
			w.drive(0, DT_HARD);
			w.sound(1, "PUNCH", V("TEKPUNCH"), 0.42f, 0.5f, {{TP_DECAY, 0.2f}});
			w.fx(1, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.4f}, {TF_DRIVE, 0.3f}});
			w.sound(2, "HAT C", P(perc::H909_CH), 0.7f, 0.58f, {{TP_DECAY, 0.25f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(3, "HAT O", P(perc::H909_OH), 0.6f, 0.42f, {{TP_DECAY, 0.07f}});
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(4, "CLAP", I909_CP, 0.6f, 0.5f, {{TP_DECAY, 0.4f}});
			w.fx(4, {{TF_VERB, 0.25f}, {TF_DRIVE, 0.2f}});
			w.drive(4, DT_HARD);
			w.sound(5, "TOM", I909_LT, 0.46f, 0.62f, {{TP_TUNE, 0.45f}, {TP_DECAY, 0.4f}});
			w.fx(5, {{TF_DRIVE, 0.3f}, {TF_ECHO, 0.1f}});
			w.drive(5, DT_TUBE);
			w.sound(6, "SNARE", I909_SD, 0.48f, 0.46f, {{TP_TUNE, 0.6f}, {TP_DECAY, 0.3f}});
			w.fx(6, {{TF_VERB, 0.15f}, {TF_DRIVE, 0.25f}});
			w.drive(6, DT_HARD);
			w.sound(7, "ZAP", V("PSY ZAP"), 0.32f, 0.5f);
			w.fx(7, {{TF_ECHO, 0.35f}, {TF_DRIVE, 0.25f}});
			w.drive(7, DT_FUZZ);
			w.alt(0, {{TP_DECAY, 0.55f}});  // the tail longer: the bass held
			w.alt(5, {{TP_TUNE, 0.6f}});
			w.alt(6, {{TP_DECAY, 0.12f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "x...x...x...x...");
			w.steps(2, "xo.oxo.oxo.oxo.o").probBelow(2, 64, 80);
			w.ratchet(2, 15, 2);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "............x...............x...").probBelow(4, 100, 70);
			w.steps(5, "..........o..x.x..........x.ox.x").probBelow(5, 64, 60);
			w.steps(6, "........................oxoxxxxx");
			for (int i = 24; i < 32; i++)
				w.cond(6, i, COND_FILL);
			w.ratchet(6, 30, 2).ratchet(6, 31, 4);
			w.steps(7, "..............................x.").cond(7, 30, ratioCond(2, 2));
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.4f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.6f}, {M_TAPE, 0.2f}, {M_SC_RELEASE, 0.25f}});
		} break;
		case kMentalKitFirst + 1: {  // ACIDCORE
			w.sound(0, "KICK", P(perc::HARDTAIL), 0.84f, 0.5f, {{TP_TUNE, 0.5f}, {TP_DECAY, 0.36f}, {TP_C1, 0.85f}, {TP_C2, 0.7f}});
			w.fx(0, {{TF_DRIVE, 0.3f}});
			w.drive(0, DT_DIGITAL);
			w.sound(1, "CRUSH", I909_BD, 0.5f, 0.5f, {{TP_TUNE, 0.3f}, {TP_DECAY, 0.3f}, {TP_C1, 0.8f}, {TP_C2, 0.8f}});
			w.fx(1, {{TF_DRIVE, 0.7f}, {TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.3f}});
			w.drive(1, DT_HARD);
			w.sound(2, "HAT C", P(perc::H909_CH), 0.7f, 0.6f, {{TP_DECAY, 0.2f}});
			w.fx(2, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.6f}});
			w.sound(3, "HAT O", P(perc::H909_OH), 0.6f, 0.4f);
			w.fx(3, {{TF_FTYPE, FK_HP}, {TF_CUTOFF, 0.5f}});
			w.sound(4, "SNARE", I909_SD, 0.5f, 0.5f, {{TP_TUNE, 0.55f}, {TP_DECAY, 0.4f}});
			w.fx(4, {{TF_VERB, 0.2f}, {TF_DRIVE, 0.35f}});
			w.drive(4, DT_DIGITAL);
			w.sound(5, "ROLL", I909_SD, 0.44f, 0.54f, {{TP_TUNE, 0.65f}, {TP_DECAY, 0.2f}});
			w.fx(5, {{TF_DRIVE, 0.3f}});
			w.drive(5, DT_HARD);
			w.sound(6, "CRASH", P(perc::H909_CRASH), 0.34f, 0.5f);
			w.sound(7, "METAL", V("METAL CH"), 0.34f, 0.32f);
			w.fx(7, {{TF_ECHO, 0.25f}, {TF_DRIVE, 0.2f}});
			w.drive(7, DT_FUZZ);
			w.alt(0, {{TP_DECAY, 0.5f}});
			w.alt(4, {{TP_DECAY, 0.15f}});
			w.steps(0, "X...X...X...X...");
			w.steps(1, "x...x...x...x.o.");
			w.steps(2, "xo.xxo.xxo.xxo.x").probBelow(2, 64, 85);
			w.steps(3, "..x...x...x...x.");
			w.steps(4, "............x..o............x.oo").probBelow(4, 64, 60);
			w.steps(5, "........................xxxxxxxx");
			for (int i = 24; i < 32; i++)
				w.cond(5, i, COND_FILL);
			w.ratchet(5, 28, 2).ratchet(5, 29, 2).ratchet(5, 30, 4).ratchet(5, 31, 4);
			w.steps(6, "x...............................................................");
			w.steps(7, "...x..x....x..x.").probBelow(7, 100, 70);
			w.machine({{M_ECHO_TIME, 3.f}, {M_ECHO_FBK, 0.35f}, {M_VERB_SIZE, 0.3f}, {M_GLUE, 0.65f}, {M_TAPE, 0.25f}, {M_SC_RELEASE, 0.2f}});
		} break;
	}
}

}  // namespace foret
