#pragma once
// CANOPEE — (lot2012 scanopee) THE POOLS OF GEN: what each style draws from.
// The owner, live: "style and genre too precise". A style had five progressions
// of four chords and two figures: two GENs of a style sounded alike. Here each
// style has a dozen progressions or more (of 2, 4 and 8 chords, the genre's
// own), six figures of strikes or more, and LOWER's arpeggio draws its rhythm
// (rests, ratchets) and its direction. Pure data, read in place (nothing
// allocated: GEN runs on the audio thread).
//
// PROGRESSIONS, a token each (space between):
//   '0'..'6'  a degree of the rack's scale (0 = I), its chord in the scale
//   'a'..'g'  degree 0..6 as a dominant 7th (V7, V/V, V/ii...: the major third
//             and the minor 7th whatever the scale; JAZZ: altered, sometimes)
//   'A'..'G'  the tritone substitute of the dominant on degree 0..6 ('E': the
//             bII7 that leads to I; same third and seventh as V7, swapped)
//   "@n"      at the end: each chord lasts n steps (else the style's own)
// A progression shorter than 32 steps comes round again up to 32; a longer one
// makes the line that long (up to 128 steps).
// FIGURES (over a chord, tiled when the chord is longer than the figure):
//   'x' the chord struck (the style's gate; held to the next strike when the
//       style's gate is 0)   'X' struck, accented   's' a short stab
//   'h' struck and held up to the next strike   '1'..'6' one note of the
//       chord (from the bottom; an arpeggiated or broken chord, Alberti)
//   '.' nothing struck (the chord held on when it is held)
// ARPEGGIO (LOWER's +ARP, a bar of the style's rate): 'x' a note, 'X' accented,
// '2' '3' a ratchet of two, three notes, '.' a rest.

#include <cstdint>

namespace canopee {

struct StylePool {
	const char* prog;
	const char* hits;
};

// Indexed by GenStyle (Lines.hpp). The first tokens are the five progressions and
// the two figures of before (as they played).
inline const StylePool& stylePool(int s) {
	static const StylePool kPools[] = {
		// PSYCHILL (a chord a bar, 1/8, held)
		{"0560 0365 0534 5600 0656 06 03 0356 5634 0653 2534 05360564 06350645",
		 "x....... x.....x. x...x... x..x..x. h.....s. x..x.... 1.2.3.2. x....x.."},
		// FOREST (a chord a bar, 1/16; dark, short stabs off the kick)
		{"01 05 06 03 00 0106 0501 0010 0600 0156 06050401 0003 0161 01000106",
		 "..x...x...x..x.. ..x..x....x...x. ..x...x...x...x. ...x..x....x..x. ..x.....x.x..... ..x..x..x.....x. .x...x...x...x.. ..s...x...s..x.."},
		// DUB (the skank on the offbeats)
		{"03 06 04 30 00 0306 0040 0603 3040 0503 0034 03060403 0005",
		 "..x...x...x...x. ..x...x...x..xx. ....x.......x... ..x.......x...x. ....x..x....x... ..x...x.....x.x. ....x...x...x..x ..X...s...X...s."},
		// AMBIENT (two bars a chord, held)
		{"05 03 53 04 30 0352 0535 2503 0406 05340352 36 0230 5430 02",
		 "x............... x.......x....... h............... x.....x......... 1...2...3...4... x...........x... h.......1...3... x..........x...."},
		// TRANCE (half a bar a chord, the gate)
		{"0526 5600 0656 0354 5306 0563 0534 5360 0645 5603 06 0365 05630564 53045304 0352",
		 "x.xx.xx. ..x...x. xxxxxxxx x.x.x.x. ..x.xx.x x..x..x. h....... xx.xx.xx"},
		// GOA (a chord a bar, the bII of phrygian)
		{"01 06 05 00 03 0106 0016 0610 0501 0040 01060501 0160 3010",
		 "x..x..x...x..x.. x.....x.x.....x. x.xx.xx.x.xx.xx. x...x...x...x... x..x..x..x..x... ..x...x...x...x. xx.xx.xx.xx.xx.x x.....x...x..x.."},
		// DOWNTEMPO (a chord a bar, 1/8, 3 + 3 + 2)
		{"0365 0536 0234 3400 0634 0356 5634 0523 3465 06 0236 03650234 5401 0345",
		 "x..x..x. x.....x. x...x.x. h..x.... x.x...x. .x..x..x 1.3.2.3. h.....xx"},
		// PROG (long suspended chords on the offbeat eighths)
		{"05 06 03 56 00 0563 0356 0506 5306 0035 05630564 0453 36",
		 "..x...x...x...x. x.....x...x..... h............... ..x.....x.....x. x.......x....... ..x..x....x..x.. h.......s...s... ..x...x...x.x.x."},
		// TRIBE (the rave stab on the offbeat eighths)
		{"0055 06 03 0065 00 0006 0050 0300 0060 05 0605 00030006 0603",
		 "..x...x...x...x. ..x...x...x.x.x. x..x..x..x..x..x ..x..x..x..x..x. ..xx..xx..xx..xx x...x...x...x... ..x...x.xx..x... s.s.s.s.s.s.s.s."},
		// TEKNO (the stab on the 3/16)
		{"00 0006 05 01 0033 0003 0500 0010 06 0605 00050006 0300 0060",
		 "x..x..x..x..x... x..x..x...x..x.x ..x..x..x..x..x. x.x..x.x..x..x.. ...x..x..x....x. x..x...x..x..x.. xx.x.xx.x.xx.x.x ..x...x...x...x."},
		// HARDTEK
		{"0011 0066 00 05 0310 01 0001 0600 0016 0060 00010006 0506 03",
		 "x.x.x.x...x.x.xx x..xx..xx..xx.x. ..x...x...x...x. x.xx.xx.x.xx.xx. xxxxxxxxxxxxxxxx x..x..x..x..x.x. ..xx..xx..xx..xx x...x.x.x...x.xx"},
		// HARDTECHNO (one dark chord, hypnotic)
		{"00 0001 0060 0101 0006 0005 0010 0600 00010006 0003 0050 06",
		 "..x...x...x...x. ..x..xx...x..xx. x............... ..x.....x.....x. ...x...x...x...x ..x...x...x.x.x. s.x.s.x.s.x.s.x. h.....x.......x."},
		// HARDCORE (the hoover chords, half a bar each)
		{"0656 0066 0560 0106 0365 0536 0645 5643 06 0354 06450635 0546 5060",
		 "x.x.x.x. x.xxx.xx X.x.x.x. h...x.x. x..x..x. xxxxxxxx ..x...x. x.x..xx."},
		// FULL-ON (the gate on the sixteenths, phrygian)
		{"01 0065 0656 0010 0360 06 0106 0016 0601 05 01060105 0061 0306",
		 "x.xx.xx.x.xx.xx. xxx.xx.xxx.xx.x. .xxx.xxx.xxx.xxx xxxxxxxxxxxxxxxx x.x.x.x.x.x.x.x. ..x...x...x...x. x.xx.x.xx.xx.x.x xx.x.xx.xx.x.xx."},
		// DARKPSY (the bII that grinds, rare stabs off the grid)
		{"01 0011 0161 0401 1010 0010 0001 06 0141 0110 01000106 0416",
		 "...x.....x....x. ..x..x.....x..x. .x.....x...x.... ....x......x...x ..x.......x..x.. x.....x......x.. ...x..x....x.... .s...s...s....x."},
		// HI-TECH (very short syncopated stabs)
		{"0106 0010 0610 0516 01 0001 06 0161 1060 01060105 0601 0040",
		 "x.xx.xxx.xx.x.xx xx.xx.xx.xxx.xx. x.x.xx.x.xx.x.xx .xx.xx.xx.xx.xx. xxxxxxxxxxxxxxxx x..xx..xx..xx..x x.xxx.xxx.xxx.xx xx.xx.x.xx.xx.x."},
		// MENTAL
		{"00 0010 05 0066 0106 01 0006 0100 0600 06 00100060 0016 0050",
		 "x..x..x...x.x... x..x..x..x..x.x. x..x..x.x..x..x. ..x...x...x...x. xx.x.xx.x.xx.x.x x...x..x..x.x... x..x..x..x..x..x s.xs.xs.xs.xs.x."},
		// ACIDCORE (half a bar a chord, on every eighth)
		{"0101 0066 0560 0160 0011 0106 0016 0601 0656 0001 01060165 0610 0606",
		 "x.x.x.x. xx.xx.x. x..x..x. xxxxxxxx ..x...x. x.xx.x.x s.s.s.s. X..xx.x."},
		// TECHNO (the dub techno chord, off the beat)
		{"00 0055 03 06 0003 05 0030 0306 0500 0040 00030006 0036 3000",
		 "..x.....x..x.... ..x...x...x..x.. ...x.....x...... ..x.......x..... ..x..x.....x.... ......x.......x. ..x...x...x...x. .x.....x..x....."},
		// FREE (no cadence, hits off any grid)
		{"0352 0415 0624 0246 0513 0361 1425 2613 0451 3602 04152635 5241 0264",
		 "x..x.x.. x...xx.x .x..x.x. x.x...x. ..xx..x. h....x.. x..x..x. 1.3.2..x"},
		// HOUSE (a chord a bar, the organ stab on the offbeats; deep: the minor vamps)
		{"0534 0055 1400 03 5340 14 0514 5302 1403 06 05340514 3456 0313 24",
		 "..x...x...x...x. ..x..x....x..x.. x.....x.....x... ..x..x..x..x..x. ...x..x...x..x.. x..x..x...x..x.. h.......x.....x. ..x...xx..x...x."},
		// FUNK (the vamp, 9th stabs on the offbeats)
		{"00 0033 0066 03 0044 0030 0040 0003 0006 0014 00300040 0600 0430",
		 "x..x..x.x.x..x.. x.xx..x..xx.x... ..x...x...x...x. x..x...x.x..x... .x.x..x..x.x..x. X..s..x.s..x..s. ...x..x....x.x.. x.x..x.x..x..x.x"},
		// DISCO (strings held, the stab on the offbeat; the V7)
		{"03e0 053e 030e 53e0 065e 03 1e 051e 0653 35 3e05 053e0f1e 0234",
		 "x....... x...x... .s.s.s.s h..s..s. x.x.x.x. h...s.s. s.ss.s.s hs.s.s.s"},
		// JAZZ (two chords a bar: ii-V-I, VI7, tritone substitutes, the fifths in cascade,
		// Dameron's turnaround, the blues)
		{"1e00 1e05 0f1e 2f1e 362f 1E00 0FBE cfbe 2F1E adaadd1e 0b1e 1e0f1E00 1e2f1e00 362f1e00 1e 1E 0f 11 00 0001 adaaddae",  // (lot2012 styles2) + MODAL vamps, a blues of eight
		 "x..x x.x. x... .x.. X..s h.s. .x.x x.s. ...x"},
		// SWING (electro swing: stabs on the swung "and")
		{"0f1e 03e0 003e 1e00 053e 0b1e cfbe 0f1E 1e 0d0e 0f1e2f1e 0fbe 0a3d0f1e",
		 ".x.x.x.x x..x.x.. x..x..x. .x...x.. X.sx.s.. h...s.s. x.x..x.x .s.s.X.."},
		// LOFI (a 7th / 9th a bar, held, struck late)
		{"0365 1400 0534 0234 3405 14 1450 3214 0563 36 3625 14051436 1E00",
		 "x....... x....x.. x..x.... 1.2.3.4. h...x... .x...... x.....x. h..1.2.3"},
		// CLASSIC (cadences, Pachelbel, the fifths falling, the Andalusian cadence, a choral)
		{"03e0 053e 0e53 530e 0be0 04523034@8 03e5 03625140@8 065e 03e051e0@4 0e 3e05 1e05@8 05e0516e@8",
		 "x............... x.......x....... 13231323 x.x.x.x. 1234 1.3.2.3. h.......x....... 12343212"},
		// WORLD (a drone and the mode)
		{"00 01 06 0010 03 0600 0106 0016 0040 0605 00010006 0300 0650",
		 "x............... x.....x......... h............... x.......x....... 1.......2....... x..x............ h...........x... 1...3...2...3..."},
		// AFRO (piano chords on the 3-3-2, modal)
		{"0306 06 0360 0560 0036 03 0603 0063 0356 0650 03060356 0630 0605",
		 "x..x..x...x..x.. x..x..x.x..x..x. x..x..x......... ..x..x..x..x..x. x...x..x..x.x... x..x..x...x...x. .x..x..x..x..x.. x..x....x..x...."},
		// DNB (liquid: a minor 9th a bar, held)
		{"0526 0356 0536 5600 0256 05 0563 3506 0635 5630 05260356 0352 06",
		 "x............... x.........x..... h............... x.....x......... x.........x..x.. h.......x....... 1...2...3...2... x..x......x....."},
		// BREAKS (short stabs over the breakbeat)
		{"06 03 0056 0560 0360 0006 0306 05 0605 0030 06030605 0036 3600",
		 "x..x..x...x..... ..x..x....x..x.. x.....x...x..... ..x...x....x..x. x..x......x..x.. ...x..x...x..... x.x...x..x...x.. .x...x....x...x."},
	};
	constexpr int n = static_cast<int>(sizeof(kPools) / sizeof(kPools[0]));
	return kPools[s < 0 ? 0 : (s >= n ? n - 1 : s)];
}

/// Arpeggio bars LOWER's +ARP draws its rhythm from (with the style's own bar),
/// by steps a bar: rests and ratchets ('2', '3').
constexpr const char* kArpPool8 = "x.x.x.x. xxxxxxxx x.xx.xx. x..x..x. x.x2x.x. xx.x.xx. x...x.x. x.xxx.x2 x..xx.x. 2.x.x.x.";
constexpr const char* kArpPool16 =
	"x.x.x.x.x.x.x.x. xxxxxxxxxxxxxxxx x.xx.xx.x.xx.xx. xx.xx.xx.xx.xx.x x..x..x..x..x.x. x.x2x.x.x.x2x.x. xxx.xxx.xxx.x2x. "
	"x.x.x...x.x.x... x..xx..xx..xx..x x.2.x.x.x.2.x.x. xx.x.xx.x2.x.xx. x...x...x...x2.. x.xx.x.xx.x..x.x X.xxX.xxX.xxX.x2";

// (lot2012 styles2) LOWER's bass and MELODY's rhythm, a bar each (8 steps at 1/8, 16 at
// 1/16), eight bass figures and six melody figures a style, the seed draws one.
// BASS: 'r' the chord's root, 'o' its octave, 'f' its fifth, 't' its third, 'p' the
//   tonic of the key (a pedal), 'w' a walking note into the next root (a half step
//   under it or a step above), '-' the note before held, '.' a rest. The first two
//   are the style's two of before (GenStyleDef::bass).
// MELODY: 'x' a note, 'X' accented, '-' the note before held, '.' a rest (a breath).
struct LinePool {
	const char* bass;
	const char* melo;
};
#define CANOPEE_PSY_MELO "x.xx.xx.x.xx.x-- x--.x--.x-.x.x.. xxx.xxx.xx.x.x-- x.x.x.xxx.x.x--- ..x..x..x.x.x--- x-xx-xx-x-x.xxx."
inline const LinePool& linePool(int s) {
	static const LinePool kLines[] = {
		// PSYCHILL
		{"r.r.rf.o r..r..f. r-----.. r...o... r.f.o.f. r..t..w. p-..r.f. ..r...r.",
		 "x---x.x. x.x.x--- x--x--x. ..x.x--- x---..x. x.xx----"},
		// FOREST
		{".rrr.rrr.rrr.rrr .rro.rrr.rro.rrf .rrr.rro.rrr.rfr .r.r.rrr.r.r.rrr .rrr.rrr.ppp.rrr ..rr.rrr..rr.rrr .rrr.rrr.rrr.rwr .ror.ror.ror.ror",
		 CANOPEE_PSY_MELO},
		// DUB
		{"r......r..f..... r.....r...o..r.. r------.f-----.. r..r....r..f.... ......r.......r. r-....f-..r-..w. p-------r---f--- r.....o.r...f...",
		 "x---..x-x---..x. ..x-..x-..x-x--- x-------..x-x--- x--x----x-x----- ..x---x-..x-x--- x---x-x-x-------"},
		// AMBIENT
		{"r....... r...f... r------- p------- r---f--- r-----w- r---o--- p---r---",
		 "x------- x---x--- x-----x. ..x----- x---..x- x--x----"},
		// TRANCE
		{"..r...r...r...r. ..r...o...r...f. ..rr..rr..rr..rr .rrr.rrr.rrr.rrr ..r...r...r..rr. ..o...r...o...r. ..r...r...f...w. r.r...r...r...r.",
		 "x---x---x-x-x--- x.x.x---x.x.x--- x--x--x-x---x--- ..x-x-x-x---x... x---x.x.x-x-xx-- x--x--x---x-x---"},
		// GOA
		{".rro.rro.rro.rro .rrr.rro.rrr.rrf .rrr.rrr.rrr.rrr .ror.ror.ror.rfr .rrr.rrr.ppp.rrr ..rr.rrr..rr.rro .rrf.rrr.rro.rrr .rrr.rrr.rrr.wrr",
		 CANOPEE_PSY_MELO},
		// DOWNTEMPO
		{"r..r.f.. r.....o. r-..r-.. r..t..f. r-----w. ..r...r. r..r..o. p-..r..w",
		 "x..x..x. x--x-.x. .x..x-x. x.x.x--. x..x.xx- ..x..x--"},
		// PROG
		{".rrr.rrr.rrr.rrr .rrf.rrr.rro.rrr ..rr..rr..rr..rr .rrr.rrr.rrr.rwr .r.r.rrr.r.r.rrr .rro.rro.rro.rro ..r...r...r...r. .rrr.ppp.rrr.ppp",
		 "x-------x---x--- ..x-..x-..x-x--- x---..x-x---..x. x--x--x-----x--- ..x---x---x-x--- x---x---x.x.x---"},
		// TRIBE
		{"rrrrrrrrrrrrrrrr rrorrrorrrorrrfr .rrr.rrr.rrr.rrr rrrrrrrrpppprrrr rorororororororo rrrfrrrorrrfrrro rr.rrr.rrr.rrr.r rrrrrrrrrrrrrwrr",
		 CANOPEE_PSY_MELO},
		// TEKNO
		{".rrr.rrr.rro.rrr .rrr.ror.rrr.rro r..r..r..r..r... .rrr.rrr.rrr.rrr ..rr.rrr..rr.rrr .rro.rro.rro.rro .rrr.rrr.ppp.rrr .rrf.rrr.rrf.rwr",
		 CANOPEE_PSY_MELO},
		// HARDTEK
		{"rrrrrrrrrrrrrrrr rrrorrrorrrorrro .rrr.rrr.rrr.rrr rrrrrrrrrrrrrfro rorororororororo rrr.rrr.rrr.rrr. rrrrpppprrrrpppp .rrrrrrr.rrrrrrr",
		 CANOPEE_PSY_MELO},
		// HARDTECHNO
		{"..r...r...r...r. ..r..rr...r..ro. ..rr..rr..rr..rr .rrr.rrr.rrr.rrr ..r...r...r..rr. ..r-..r-..r-..r- ..p...p...r...r. ...r...r...r...r",
		 CANOPEE_PSY_MELO},
		// HARDCORE
		{"rorororororororo rorororoffffoooo rrrrrrrrrrrrrrrr r.r.r.r.r.r.r.r. rorororofofofofo r-r-r-r-o-o-o-o- rrorrrorrrorrror rorororororowowo",
		 "x.x.x.x.x.x.x.x. x-x-x-xxx-x-x--- xx.xx.xx.x.x.x-- x---x---x-x-x-x- x.xxx.xxx.x.x--- x-x.x-x.x-xxx---"},
		// FULL-ON
		{".rrr.rrr.rrr.rrr .rrr.rrr.rro.rrf .ror.ror.ror.ror ..rr.rrr..rr.rrr .rrr.rrr.ppp.rrr .rrr.rrf.rrr.rro .rrr.rrr.rrr.rwr .r.r.rrr.r.r.rrr",
		 CANOPEE_PSY_MELO},
		// DARKPSY
		{".rrr.rrr.rrr.rrr .rrr.rro.rrr.rrr .r.r.rrr.r.r.rrr ..rr.rrr..rr.rrr .rrr.rrr.ppp.rrr .rrr.rrr.rrr.rrf .rr..rrr.rr..rrr .rrr.rwr.rrr.rwr",
		 CANOPEE_PSY_MELO},
		// HI-TECH
		{".rrr.rrr.rrr.rrr .rro.rrr.rro.rrr .r.r.rrr.r.r.rrr .rrr.ror.rrr.ror ..rr.rrr..rr.rrr .rrr.rrr.rrr.rwr .rrf.rrr.rrf.rrr .rrr.ppp.rrr.ppp",
		 CANOPEE_PSY_MELO},
		// MENTAL
		{".rrr.rro.rrr.rro rrrorrrorrrorrro .rrr.rrr.rrr.rrr rrrrrrrrrrrrrrrr .ror.ror.ror.ror r.rr.rr.r.rr.rr. .rrr.rrr.ppp.rro rrr.rrr.rrr.rwr.",
		 CANOPEE_PSY_MELO},
		// ACIDCORE
		{"rrrrrrrrrrrrrrrr rrorrrorrrorrrfr .rrr.rrr.rrr.rrr rorororororororo rr.rrr.rrr.rrr.r rrrrrrrrpppprrrr rrrfrrrorrrfrrwr r.r.rrr.r.r.rrr.",
		 CANOPEE_PSY_MELO},
		// TECHNO
		{"r...r...r...r... r..r..r...r..r.. ..r...r...r...r. r-..r-..r-..r-.. r..r..r.r..r..r. r-------r---f--- ..r..r....r..r.. r...r...f...w...",
		 "..x...x...x..x-- x-..x-..x-..x--- ..x.x...x.x.x--- x.....x...x.x--- ...x..x....x.x-- x---..x-..x-x---"},
		// FREE
		{"r..o.f..r.f..o.. r.f...o..r..f.r. r.t..f..w...o... ..r..f.t....r.o. r---..f-..t-..w. o..r..t..f..r... r.....w.f..t.... .r..o..f..r..w..",
		 "x..x.x...xx.x--- .x...xx.x..x.x-- x-.x..x-.x...x.. ..xx.x..x-x...x- x...x.xx..x.x--- .x.x...x-..xx..."},
		// HOUSE
		{"..r...r...r...r. ..r..o....r...f. ..r...o...r...o. r..r..r...r..r.. ..rr..r...rr..r. ..r..r.r..r..r.w r-..r-..r-..r-.. ..r...r...t...w.",
		 "..x...x...x.x--- x..x..x...x.x--- ..x.x..x..x.x--- x---..x-..x-x... ..xx..x...xx..x. x.x...x.x.x.x---"},
		// FUNK
		{"r..o.r.fr.o..r.. r.ro..r.o.r..f.r r..r..o.r.r..o.. r...o..rr..fo.r. r.rr..o..r.r..w. r-..o.r.r..o..t. r..o..ro..r.o.ro r.o.r..or.o..wr.",
		 "x..x..x.x.x..x.. x.xx..x..xx.x--- .x.x..x.xx.x..x- x...x.xx..x.x.x. xx..x.x..x.xx--- ..x.xx.x..x.x---"},
		// DISCO
		{"roroo.ro rorororo r.o.r.o. ro.oro.o rorofofo rorororw r.ororor rofororo",
		 "x.x.x.xx .x.x.x.x x-x.x-x. xx.x.xx. x...x.x. x.xxx.x."},
		// JAZZ (the walk: root, third or fifth, a note into the next chord)
		{"r.f.r.f. r.f.o.f. r.t.f.w. r.f.t.w. r.o.f.w. r.w.f.w. r..fr.w. r-..f.w.",
		 "xxxxxxx. .x.x.xx- x--.x.x. xx.x..x- .xxx.x.x x.x.xxx."},
		// SWING
		{"r.r.r.r. r.f.r.o. r.t.f.w. r.o.r.o. r.f.o.w. r.r.f.f. r.w.r.w. r.t.r.f.",
		 ".x.x.x.x x.xx.x-- x..x.x.x .xx.x-x. xx.x.xx. x-.x-.x."},
		// LOFI
		{"r....r.. r..r..f. r-...r.. r..t.f.. r-..f-w. ..r..r.. r....ow. r.....f-",
		 "x--.x... .x..x-x. x.x..x-- ..x.x.x- x---.xx. x..x.x--"},
		// CLASSIC
		{"r....... r...f... r------- r.r.r.r. r.o.r.o. r.t.f.t. p------- r...t.w.",
		 "x.x.x.x. x-x.x.x- xxxxx.x. x--.x.x. x.xxx--- x-.xx.x."},
		// WORLD
		{"r............... r.......f....... p--------------- r-------f------- p-------r------- r..r..r......... r-------r---w--- r.....r.f.......",
		 "x---x---x-x-x--- x-------x---x-x- x--x--x-x------- x---x-x-x---.... ..x-x---x-x-x--- x-x-x---x---x---"},
		// AFRO
		{"r..r..r.r..r..r. r..o..r.r..f..r. r..r..r...r..r.. r-.r-.r-r-.r-.r- r.....r.r.....r. r..t..f.r..t..w. ..r..r....r..r.. p..r..r.p..r..r.",
		 "x..x..x...x..x-- x..x..x.x..x..x. ..x..x..x...x--- x-.x-.x-..x.x--- x..x....x..x.x-- .x..x..x..x.x---"},
		// DNB
		{"r.........r..... r.....r...f..... r-------..r----- r.........r..w.. r-....r-..f-.... r.......r.r..... r---------o----- r.....r...r...w.",
		 "x-------..x-x--- x---x---x.x.x--- x--x--x---x----- ..x-x---..x-x--- x---..x---x-x--- x-x-x---x-------"},
		// BREAKS
		{"r..r..r...r.r... r.....rr..r..f.. r..r......r..r.. r.r...r..r..r... r-..r-....r-.f.. r.....r.r.r...w. ..r..r..r...r... r..o..r...f..r..",
		 "x..x..x...x.x--- ..x..x..x.x.x--- x-.x...xx-.x.x.. x...x.x.x..x.x-- ..x.x..x..xx.x-- x.x..x..x.x.x---"},
	};
	constexpr int n = static_cast<int>(sizeof(kLines) / sizeof(kLines[0]));
	return kLines[s < 0 ? 0 : (s >= n ? n - 1 : s)];
}
#undef CANOPEE_PSY_MELO

// (lot2012 styles2) SUB-GENRES: the broad styles mixed bebop, blues and ballads, deep and
// Chicago house in one pool. A GEN draws one sub-genre (subOf, by the seed) and takes
// its progressions, its chord figures, its bass and its melody from it; its name on
// GEN's line. Each list is token numbers of the pools above, 'a' = the first.
struct SubGenre {
	const char* name;  // 8 characters at most
	const char* progs;
	const char* hits;
	const char* bass;
	const char* melo;
};
/// The sub-genres of style `s` (Lines.hpp GenStyle: JAZZ 23, HOUSE 20, FUNK 21, CLASSIC 26); `n` their count.
inline const SubGenre* subGenres(int s, int& n) {
	static const SubGenre kJazz[] = {
		{"BEBOP", "abcdhklmn", "abdegi", "cdef", "abef"},
		{"BALLAD", "acefno", "cfh", "ahb", "cd"},
		{"BOSSA", "abfqpi", "abg", "ag", "bdf"},
		{"MODAL", "rst", "cfi", "abe", "ce"},
		{"BLUES", "ju", "abeg", "cdf", "adf"},
	};
	static const SubGenre kHouse[] = {
		{"DEEP", "cfjmnd", "becg", "befh", "aef"},
		{"CHICAGO", "aegklh", "adhf", "acdg", "bcd"},
		{"GARAGE", "agiklb", "fgba", "abde", "bef"},
	};
	static const SubGenre kFunk[] = {
		{"JB", "ahfd", "afhd", "abcg", "abd"},
		{"SOUL", "begkm", "cgd", "adf", "cef"},
		{"JAZZFUNK", "jiclm", "beg", "behd", "bdf"},
	};
	static const SubGenre kClassic[] = {
		{"BAROQUE", "fhjnme", "deh", "defh", "abcf"},
		{"ROMANTIC", "icdlgb", "abgf", "bch", "bde"},
		{"MINIMAL", "abkig", "cehd", "acg", "ac"},
	};
	switch (s) {
		case 23: n = 5; return kJazz;
		case 20: n = 3; return kHouse;
		case 21: n = 3; return kFunk;
		case 26: n = 3; return kClassic;
		default: n = 0; return nullptr;
	}
}
/// The sub-genre a GEN of style `s` at `seed` draws (-1: the style has none).
inline int subOf(int s, uint32_t seed) {
	int n = 0;
	subGenres(s, n);
	if (n <= 0)
		return -1;
	uint32_t h = (seed ^ 0x5B6E17u) * 0x85EBCA6Bu;
	h ^= h >> 15;
	h *= 0x2C1B3C6Du;
	h ^= h >> 12;
	return static_cast<int>(h % static_cast<uint32_t>(n));
}
/// Sub-genre `sub` of style `s` (nullptr: none).
inline const SubGenre* subGenre(int s, int sub) {
	int n = 0;
	const SubGenre* g = subGenres(s, n);
	return g && sub >= 0 && sub < n ? &g[sub] : nullptr;
}
/// Its name ("" none).
inline const char* subName(int s, int sub) {
	const SubGenre* g = subGenre(s, sub);
	return g ? g->name : "";
}
/// Item `k` of a sub-genre's list (a token number of its pool).
inline int subItem(const char* list, int k) { return list[k] - 'a'; }
/// A main and another item drawn from a list of `n` (amount < 0.05: the first, as
/// GEN's figures), mapped through `list` when there is one. The dice: LineDice-like `D`.
template <class D>
inline void pickTwo(D& dice, int n, const char* list, float amount, int& main, int& alt) {
	main = 0;
	alt = 0;
	if (n > 1) {
		main = amount < 0.05f ? 0 : static_cast<int>(dice.below(n));
		alt = static_cast<int>(dice.below(n - 1));
		alt += alt >= main ? 1 : 0;
	}
	if (list) {
		main = subItem(list, main);
		alt = subItem(list, alt);
	}
}

// --- reading the tokens (in place) ----------------------------------------------------
/// How many tokens (space separated) `s` holds.
inline int poolCount(const char* s) {
	int n = 0;
	bool in = false;
	for (; s && *s; s++) {
		const bool sp = *s == ' ';
		if (!sp && !in)
			n++;
		in = !sp;
	}
	return n;
}
/// Token `i` of `s`: where it starts, its length (0: none).
inline const char* poolToken(const char* s, int i, int& len) {
	len = 0;
	int n = -1;
	bool in = false;
	for (const char* p = s; p && *p; p++) {
		const bool sp = *p == ' ';
		if (!sp && !in && ++n == i) {
			const char* q = p;
			while (*q && *q != ' ')
				q++;
			len = static_cast<int>(q - p);
			return p;
		}
		in = !sp;
	}
	return s;
}
/// A progression read: its chords (codes as written), how long each lasts (0: the style's).
struct PoolProg {
	int n = 0;
	char code[8] = {};
	int dur = 0;
};
inline PoolProg poolProg(const char* s, int i) {
	PoolProg p;
	int len = 0;
	const char* t = poolToken(s, i, len);
	int k = 0;
	for (; k < len && t[k] != '@'; k++)
		if (p.n < 8)
			p.code[p.n++] = t[k];
	if (k < len && t[k] == '@')
		for (k++; k < len && t[k] >= '0' && t[k] <= '9'; k++)
			p.dur = p.dur * 10 + (t[k] - '0');
	if (p.n <= 0) {
		p.n = 1;
		p.code[0] = '0';
	}
	return p;
}
/// The degree (0..6) of a code, and what it is: 0 in the scale, 1 a dominant 7th, 2 a tritone substitute.
inline int poolDegree(char c, int* kind = nullptr) {
	int k = 0, d = 0;
	if (c >= 'a' && c <= 'g') {
		k = 1;
		d = c - 'a';
	}
	else if (c >= 'A' && c <= 'G') {
		k = 2;
		d = c - 'A';
	}
	else if (c >= '0' && c <= '9')
		d = c - '0';
	if (kind)
		*kind = k;
	return d;
}

}  // namespace canopee
