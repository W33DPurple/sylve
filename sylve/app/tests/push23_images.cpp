// push23_images OUT_FOLDER : the picture of the Push 2 and 3 for real pages of the machines (their
// lines, as the robot writes them). No device, no port. The pictures are looked at by eye.
//   python build/tmp/cc.py . app/tests/push23_images.cpp build/tmp/images.exe src/push/Screen.cpp
#include "push/Screen.hpp"
#include "push/ScreenPng.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>

using namespace push;

struct Page {
	const char* name;
	uint32_t accent;
	Line4 role;
	uint8_t touched;
	const char* lines[4];
	const char* above;
	const char* below;
	uint32_t aboveLed[8], belowLed[8];
};
constexpr uint32_t A = 0xFF5400, a = 0x591D00, G = 0x00FF00, g = 0x005900, R = 0xFF0000, Y = 0xFFFF00, o = 0;
static const char* kNames = "FORET    RACINE  CANOPEE  CT>CNPE BRUME    EPINE   SEVE     -       ";
static const char* kNone = "                                                                    ";
static const Page kPages[] = {
	{"01_ecorce_eq", 0xC8885A, Line4::Above, 0,
		{"ECORCE A1:CLUB EQ 3/8 LISTEN INS  S -11.9  I -10.9 TP -1.0 GR 8.2   ",
		 "P1 Type  P1 Freq P1 Gain  P1 Q    P1 Part  P1 Dyn  P1 Thr   Listen  ",
		 "bell     232Hz   -11.0dB  1.00    sides    +0.0dB  -30dBFS  ON      ",
		 " INPUT    CUT     GLUE    [EQ]     ENERGY   GEN     LIMIT    +METER "}, kNone, kNames, {a, a, a, A, a, a, a, a}, {g, g, g, g, g, G, g, o}},
	{"02_canopee_jeu", 0x5CCFA6, Line4::Below, 1,
		{"CANOPEE  S1:JUNO  NOTE   MUTE     EMPTY Brws=SOUND Shift+New=GEN    ",
		 "Cutoff   Reso    Env Amt  Attack  Decay    Sustain Release  LFORate ",
		 "47%      0%      32%      2%      29%      63%     11%      52%     ",
		 kNames}, "LATCH    LAYOUT  VOICING  FLAVOUR V.LEAD   ARP     SEQ      FILL    ", kNone, {A, a, a, a, o, a, a, o}, {g, g, G, g, g, g, g, o}},
	{"03_canopee_ampli", 0x5CCFA6, Line4::Above, 0x40,
		{"CANOPEE  S1:CZ101  AMP 1/4                         AMP 1/4          ",
		 "Attack   Decay   Sustain  Release Level    InsDose Pan      Fine    ",
		 "0%       --      100%     49%     100%     100%    C        +0ct    ",
		 " SOURCE   FILTER [AMP]     FX      MOD      SEQ    MACHINE   +CZ101 "}, kNone, kNames, {a, a, A, a, a, a, a, a}, {g, g, G, g, g, g, g, o}},
	{"04_foret", 0xE89A3C, Line4::Above, 0,
		{"FORET  1:TWEEK   NOTE             ALT = rows 3-4   UNDO 4/10 : VOICE",
		 "TUNE     DECAY   TONE     ATTACK  LEVEL    PAN     VOICE    FAMILY  ",
		 "G1       50%     50%      50%     95%      C       808 BD   KICK1/70",
		 "TWEEK    CLAP    HAT C    HAT O   TOM      RUMBLE  HAT O    THUNK   "}, kNone, kNames, {G, a, a, a, a, a, a, R}, {G, g, g, g, g, g, g, o}},
	{"05_foret_tempo", 0xE89A3C, Line4::Below, 0,
		{"FORET  1:KICK    CLIP P1          len 16 pg 1/1    A1 ENERGY 50     ",
		 "TUNE     DECAY   DUST     STEAM   LEVEL    PAN     VOICE    FAMILY  ",
		 "47%      37%     33%      17%     100%     L30     PB STEAM SNARE   ",
		 "FORET    RACINE  CT>RACN  CANOPEE SEVE     4/4     145.0bpm 16 54%  "}, kNone, kNone, {A, a, a, a, o, o, o, o}, {G, g, g, g, g, o, o, o}},
	{"06_rosee", 0x8CC8E8, Line4::Above, 0x10,
		{"ROSEE  1:bell    SOURCE 7/7                        SOURCE 7/7       ",
		 "DropKind GateKindMemory   BodyKindWidth    Scatter Distance Vary    ",
		 "BUBBLE   GLOW    73%      BOWL    69%      58%     45%      35%     ",
		 "[SOURCE]  FILTER  AMP      FX      MOD      SEQ    MACHINE  +CLIMATE"}, kNone, kNames, {A, a, a, a, a, a, a, a}, {g, g, g, g, g, g, g, o}},
	{"07_brume_effets", 0xA8B0D0, Line4::Below, 0,
		{"Brume    FX:CORE BUSES            CORE BUS A: GRAMPIAN  (all machine",
		 "GRAMPIAN B ECHO  C GRAINS SHIMMER RET A    RET B   RET C    RET D   ",
		 "GRAMPIAN ECHO    GRAINS   SHIMMER -2.3dB   -2.3dB  -2.3dB   -2.3dB  ",
		 kNames}, " SOURCE   FILTER  AMP     [FX]     MOD      SEQ    MACHINE          ", kNone, {a, a, a, A, a, a, a, o}, {g, g, g, g, G, g, g, o}},
	{"08_sets_message", 0xEDE3CC, Line4::Sentence, 0,
		{"SETS SET 02      1 BAR            REC off          SYNC OFF         ",
		 "SET 01   SET 02  --       --      --       --      --       --      ",
		 "4:QUANT 3:OFF LD 3:FOL LNK  2:REC 2:STEM 24 32     1:RAMP  8:REL    ",
		 "SET 02 SAVED: the whole rack (patterns, sounds, mix, FX, Core)      "}, kNone, kNames, {o, A, o, o, o, o, o, o}, {g, g, g, g, g, g, g, o}},
	{"09_atelier_sequence", 0xC890E8, Line4::Below, 4,
		{"ATELIER  LEAD    SEQ P1           SEQ: steps, keys  Note = PLAY     ",
		 "NOTE     VEL     GATE     PROB    COND                      SLIDE   ",
		 "D4       100     2/4      100 %   always                    off     ",
		 "FORET    RACINE  CANOPEE  CT>CNPE ATELIER  SEVE    -        -       "}, kNone, kNone, {a, a, a, a, a, a, a, a}, {g, g, g, g, G, g, o, o}},
	{"10_volume_tenu", 0xEDE3CC, Line4::Sentence, 0,
		{"CORE BUS         LEVEL            all in           1-8              ",
		 "FORET    RACINE  CANOPEE  CHANT   ATELIER  BRUME   -        -       ",
		 "-3.0dB   -6.2dB  -4.1dB   -inf    -9.0dB   -12.4dB +0.0dB   +0.0dB  ",
		 "MASTER -1.5 dB    peak -0.8 dB    ECORCE masters  CEIL -1.2dB       "}, kNone, kNames, {G, a, a, R, a, a, o, o}, {G, g, g, g, g, g, g, o}},
	{"11_confluence", 0x5AA8F0, Line4::Above, 0,
		{"CONFLUENCE A:Lowlands drift     126.00 8A        B:Night market 3:12",
		 "Low      Mid     High     Filter  Pitch    Keylock Echo     Volume  ",
		 "-12.0dB  +0.0dB  +0.0dB   -35%    +1.24%   on      0%       82%     ",
		 " DECKS    LOOPS   CUES     FX     [STEMS]  LIBRARY MIXER    SETUP   "}, kNone, kNames, {a, a, a, a, A, a, a, a}, {g, g, g, g, g, g, g, o}},
	{"12_vide", 0xEDE3CC, Line4::Below, 0,
		{"PUSH CORE        no instrument    add FORET, RACINECANOPEE, ROSEE...", kNone, kNone,
		 "-        -       -        -       -        -       -        -       "}, kNone, kNone, {}, {}},
};

int main(int n, char** v) {
	if (n < 2) return 1;
	static uint8_t rgb[kScreenWidth * kScreenHeight * 3];
	double worst = 0.0;
	for (const Page& p : kPages) {
		ScreenState s;
		for (int l = 0; l < 4; l++) std::memcpy(s.line[l], p.lines[l], 68);
		std::memcpy(s.above, p.above, 68), std::memcpy(s.below, p.below, 68);
		s.apart = !std::strcmp(p.name, "12_vide"), s.role = p.role, s.accent = p.accent, s.touched = p.touched;
		std::memcpy(s.aboveLed, p.aboveLed, sizeof(s.aboveLed)), std::memcpy(s.belowLed, p.belowLed, sizeof(s.belowLed));
		const auto t = std::chrono::steady_clock::now();
		drawScreen(s, rgb);
		worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
		if (!png::write(std::string(v[1]) + "/" + p.name + ".png", rgb, kScreenWidth, kScreenHeight)) return std::printf("not written: %s\n", p.name), 1;
	}
	std::printf("%d pictures, the longest drawn in %.2f ms\n", int(sizeof(kPages) / sizeof(kPages[0])), worst);
}
