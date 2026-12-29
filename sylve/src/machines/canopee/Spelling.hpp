#pragma once
// (lot 21, 2026-12-28) English text to the phonemes of Voix.hpp: what SOURCE's
// phrases written by hand are read with. Pure C++17, no Rack header. It allocates:
// never on the audio thread (Lyrics.hpp calls it when a line is typed or a session read).
//
// SOURCES. The letter-to-sound rules are those of the US Naval Research Laboratory
// [H. S. Elovitz, R. W. Johnson, A. McHugh, J. E. Shore, "Automatic translation of
// English text to phonetics by means of letter-to-sound rules", NRL Report 7948,
// January 1976: a work of the US government, in the public domain], written again here
// from their principle (a letter group, what stands on its left and right, its sound) in
// ARPAbet, some of them changed. The list of words they misread (kKnown), the endings, the
// stress and the numbers are this house's.
// (est.) the stress of a word that is not in the list.
//
// WHAT CAN BE WRITTEN. Words; numbers (303 = three oh three, 140 = one forty); "ma-chine"
// = machine; [T EH1 K N OW] = the phonemes themselves, 1 after the stressed vowel;
// "~" alone = the vowel before goes on, on a note more (SING).
#include "SpellingWords.hpp"
#include "Voix.hpp"

#include <cstdlib>
#include <string>
#include <vector>

namespace voix {
namespace spelling {

// clang-format off
/// The words the rules misread, and those a voice in this music says most.
constexpr WordDef kKnown[] = {
	{"A", "AH"}, {"ABOUT", "AH B AW1 T"}, {"ABOVE", "AH B AH1 V"}, {"ACROSS", "AH K R AO1 S"}, {"AFTER", "AE1 F T ER"}, {"ALIVE", "AH L AY1 V"},
	{"ALL", "AO L"}, {"ALONE", "AH L OW1 N"}, {"ALWAYS", "AO1 L W EY Z"}, {"AM", "AE M"}, {"AMEN", "EY M EH1 N"}, {"AN", "AE N"}, {"AND", "AE N D"},
	{"ANGEL", "EY1 N JH AH L"}, {"ANOTHER", "AH N AH1 DH ER"}, {"ANY", "EH1 N IY"}, {"ARE", "AA R"}, {"AROUND", "ER AW1 N D"}, {"AS", "AE Z"},
	{"AWAY", "AH W EY1"}, {"BABY", "B EY1 B IY"}, {"BACK", "B AE K"}, {"BE", "B IY"}, {"BEAUTIFUL", "B Y UW1 T IH F AH L"}, {"BECAUSE", "B IH K AO1 Z"},
	{"BEEN", "B IH N"}, {"BEFORE", "B IH F AO1 R"}, {"BEHIND", "B IH HH AY1 N D"}, {"BELIEVE", "B IH L IY1 V"}, {"BELOW", "B IH L OW1"},
	{"BEYOND", "B IH AA1 N D"}, {"BLOOD", "B L AH D"}, {"BODY", "B AA1 D IY"}, {"BOTH", "B OW TH"}, {"BRAIN", "B R EY N"}, {"BREAK", "B R EY K"},
	{"BREATH", "B R EH TH"}, {"BREATHE", "B R IY DH"}, {"BROTHER", "B R AH1 DH ER"}, {"BURN", "B ER N"}, {"BUT", "B AH T"}, {"BYE", "B AY"},
	{"CAN", "K AE N"}, {"CHANGE", "CH EY N JH"}, {"CHILDREN", "CH IH1 L D R AH N"}, {"CHORUS", "K AO1 R AH S"}, {"CIRCUIT", "S ER1 K IH T"},
	{"CITY", "S IH1 T IY"}, {"CLOSE", "K L OW Z"}, {"COLOR", "K AH1 L ER"}, {"COLOUR", "K AH1 L ER"}, {"COME", "K AH M"}, {"CONTROL", "K AH N T R OW1 L"},
	{"COSMIC", "K AA1 Z M IH K"}, {"COULD", "K UH D"}, {"CRAZY", "K R EY1 Z IY"}, {"DANGER", "D EY1 N JH ER"}, {"DEAD", "D EH D"}, {"DEATH", "D EH TH"},
	{"DEEP", "D IY P"}, {"DESTROY", "D IH S T R OY1"}, {"DEVIL", "D EH1 V AH L"}, {"DIGITAL", "D IH1 JH IH T AH L"}, {"DIVINE", "D IH V AY1 N"},
	{"DO", "D UW"}, {"DOES", "D AH Z"}, {"DONE", "D AH N"}, {"DON'T", "D OW N T"}, {"DOPE", "D OW P"}, {"DOSE", "D OW S"}, {"DREAM", "D R IY M"},
	{"DUB", "D AH B"}, {"EARTH", "ER TH"}, {"ELECTRIC", "IH L EH1 K T R IH K"}, {"ELECTRO", "IH L EH1 K T R OW"}, {"ENTER", "EH1 N T ER"},
	{"ESCAPE", "IH S K EY1 P"}, {"ETERNAL", "IH T ER1 N AH L"}, {"EVER", "EH1 V ER"}, {"EVERY", "EH1 V R IY"}, {"EVERYBODY", "EH1 V R IY B AA D IY"},
	{"EVERYTHING", "EH1 V R IY TH IH NG"}, {"EYE", "AY"}, {"EYES", "AY Z"}, {"FATHER", "F AA1 DH ER"}, {"FEAR", "F IY R"}, {"FEEL", "F IY L"},
	{"FLOOR", "F L AO R"}, {"FOREVER", "F ER EH1 V ER"}, {"FREQUENCY", "F R IY1 K W AH N S IY"}, {"FRIEND", "F R EH N D"}, {"FROM", "F R AH M"},
	{"FUNK", "F AH NG K"}, {"FUNKY", "F AH1 NG K IY"}, {"FUTURE", "F Y UW1 CH ER"}, {"GALAXY", "G AE1 L AH K S IY"}, {"GET", "G EH T"}, {"GIRL", "G ER L"},
	{"GIVE", "G IH V"}, {"GOA", "G OW1 AH"}, {"GOD", "G AA D"}, {"GONE", "G AO N"}, {"GOOD", "G UH D"}, {"GOTTA", "G AA1 T AH"}, {"GREAT", "G R EY T"},
	{"HALLELUJAH", "HH AE L AH L UW1 Y AH"}, {"HAS", "HH AE Z"}, {"HAVE", "HH AE V"}, {"HE", "HH IY"}, {"HEAD", "HH EH D"}, {"HEAR", "HH IY R"},
	{"HEART", "HH AA R T"}, {"HEAVEN", "HH EH1 V AH N"}, {"HEAVY", "HH EH1 V IY"}, {"HER", "HH ER"}, {"HEY", "HH EY"}, {"HOLY", "HH OW1 L IY"},
	{"HOUSE", "HH AW S"}, {"HOW", "HH AW"}, {"HUMAN", "HH Y UW1 M AH N"}, {"HUNDRED", "HH AH1 N D R AH D"}, {"I", "AY"}, {"I'M", "AY M"},
	{"INFINITY", "IH N F IH1 N IH T IY"}, {"INSIDE", "IH N S AY1 D"}, {"INTO", "IH1 N T UW"}, {"IRON", "AY1 ER N"}, {"IS", "IH Z"}, {"IT", "IH T"},
	{"IT'S", "IH T S"}, {"JOURNEY", "JH ER1 N IY"}, {"KEEP", "K IY P"}, {"KNOW", "N OW"}, {"LAUGH", "L AE F"}, {"LET'S", "L EH T S"},
	{"LIGHT", "L AY T"}, {"LISTEN", "L IH1 S AH N"}, {"LITTLE", "L IH1 T AH L"}, {"LIVE", "L IH V"}, {"LOSE", "L UW Z"}, {"LOST", "L AO S T"},
	{"LSD", "EH L EH S D IY1"}, {"MACHINES", "M AH SH IY1 N Z"}, {"MAGIC", "M AE1 JH IH K"}, {"MANY", "M EH1 N IY"}, {"MATRIX", "M EY1 T R IH K S"},
	{"ME", "M IY"}, {"MELODY", "M EH1 L AH D IY"}, {"MESSAGE", "M EH1 S IH JH"}, {"MONEY", "M AH1 N IY"}, {"MOON", "M UW N"}, {"MOTHER", "M AH1 DH ER"},
	{"MOTHERSHIP", "M AH1 DH ER SH IH P"}, {"MUSIC", "M Y UW1 Z IH K"}, {"MY", "M AY"}, {"MYSTIC", "M IH1 S T IH K"}, {"NATURE", "N EY1 CH ER"},
	{"NEED", "N IY D"}, {"NEVER", "N EH1 V ER"}, {"NOTHING", "N AH1 TH IH NG"}, {"OCEAN", "OW1 SH AH N"}, {"OF", "AH V"}, {"OH", "OW"},
	{"OHM", "OW M"}, {"OKAY", "OW K EY1"}, {"OM", "OW M"}, {"ONCE", "W AH N S"}, {"ONLY", "OW1 N L IY"}, {"OPEN", "OW1 P AH N"}, {"OTHER", "AH1 DH ER"},
	{"OUR", "AW ER"}, {"OUT", "AW T"}, {"OVER", "OW1 V ER"}, {"OXYGEN", "AA1 K S IH JH AH N"}, {"PEOPLE", "P IY1 P AH L"}, {"PLANET", "P L AE1 N AH T"},
	{"PLEASE", "P L IY Z"}, {"PRESSURE", "P R EH1 SH ER"}, {"PSYCHEDELIC", "S AY K AH D EH1 L IH K"}, {"PSYCHO", "S AY1 K OW"}, {"PUSH", "P UH SH"},
	{"PUT", "P UH T"}, {"QUESTION", "K W EH1 S CH AH N"}, {"RADIO", "R EY1 D IY OW"}, {"READY", "R EH1 D IY"}, {"REALITY", "R IY AE1 L IH T IY"},
	{"RELEASE", "R IH L IY1 S"}, {"REPEAT", "R IH P IY1 T"}, {"RETURN", "R IH T ER1 N"}, {"REVOLUTION", "R EH V AH L UW1 SH AH N"}, {"RHYTHM", "R IH1 DH AH M"},
	{"SAID", "S EH D"}, {"SAY", "S EY"}, {"SAYS", "S EH Z"}, {"SCIENCE", "S AY1 AH N S"}, {"SHAKE", "SH EY K"}, {"SHE", "SH IY"}, {"SHOULD", "SH UH D"},
	{"SIGNAL", "S IH1 G N AH L"}, {"SILENCE", "S AY1 L AH N S"}, {"SISTER", "S IH1 S T ER"}, {"SKY", "S K AY"}, {"SOME", "S AH M"}, {"SOUL", "S OW L"},
	{"SPIRAL", "S P AY1 R AH L"}, {"SPIRIT", "S P IH1 R AH T"}, {"STAR", "S T AA R"}, {"STARS", "S T AA R Z"}, {"STEREO", "S T EH1 R IY OW"}, {"STOP", "S T AA P"},
	{"STORM", "S T AO R M"}, {"STRANGE", "S T R EY N JH"}, {"SUN", "S AH N"}, {"SUGAR", "SH UH1 G ER"}, {"SURE", "SH UH R"}, {"SYLVE", "S IH L V"},
	{"SYNTH", "S IH N TH"}, {"TECHNO", "T EH1 K N OW"}, {"TECHNOLOGY", "T EH K N AA1 L AH JH IY"}, {"THAT", "DH AE T"}, {"THE", "DH AH"}, {"THEIR", "DH EH R"},
	{"THEM", "DH EH M"}, {"THEN", "DH EH N"}, {"THERE", "DH EH R"}, {"THESE", "DH IY Z"}, {"THEY", "DH EY"}, {"THIS", "DH IH S"}, {"THOSE", "DH OW Z"},
	{"THOUSAND", "TH AW1 Z AH N D"}, {"THROUGH", "TH R UW"}, {"TO", "T UW"}, {"TODAY", "T AH D EY1"}, {"TOGETHER", "T AH G EH1 DH ER"}, {"TONIGHT", "T AH N AY1 T"},
	{"TOO", "T UW"}, {"TOUCH", "T AH CH"}, {"TOWARD", "T AH W AO1 R D"}, {"TRUE", "T R UW"}, {"UNDER", "AH1 N D ER"}, {"UNIVERSE", "Y UW1 N IH V ER S"},
	{"US", "AH S"}, {"VIBRATION", "V AY B R EY1 SH AH N"}, {"VIOLENCE", "V AY1 AH L AH N S"}, {"VIRUS", "V AY1 R AH S"}, {"VISION", "V IH1 ZH AH N"},
	{"VOICE", "V OY S"}, {"WANNA", "W AA1 N AH"}, {"WANT", "W AA N T"}, {"WAR", "W AO R"}, {"WAS", "W AH Z"}, {"WE", "W IY"}, {"WE'RE", "W IY R"},
	{"WERE", "W ER"}, {"WHAT", "W AH T"}, {"WHERE", "W EH R"}, {"WHO", "HH UW"}, {"WHOLE", "HH OW L"}, {"WHY", "W AY"}, {"WILL", "W IH L"}, {"WITH", "W IH DH"},
	{"WITHIN", "W IH DH IH1 N"}, {"WITHOUT", "W IH DH AW1 T"}, {"WOMAN", "W UH1 M AH N"}, {"WORD", "W ER D"}, {"WORDS", "W ER D Z"}, {"WOULD", "W UH D"},
	{"YOU", "Y UW"}, {"YOUR", "Y AO R"}, {"YOU'RE", "Y AO R"}, {"YEAH", "Y AE"},
	{"ELEVEN", "IH L EH1 V AH N"}, {"TWELVE", "T W EH L V"}, {"THIRTEEN", "TH ER T IY1 N"}, {"FOURTEEN", "F AO R T IY1 N"}, {"FIFTEEN", "F IH F T IY1 N"},
	{"SIXTEEN", "S IH K S T IY1 N"}, {"SEVENTEEN", "S EH V AH N T IY1 N"}, {"EIGHTEEN", "EY T IY1 N"}, {"NINETEEN", "N AY N T IY1 N"}, {"TWENTY", "T W EH1 N T IY"},
	{"THIRTY", "TH ER1 T IY"}, {"FORTY", "F AO1 R T IY"}, {"FIFTY", "F IH1 F T IY"}, {"SIXTY", "S IH1 K S T IY"}, {"SEVENTY", "S EH1 V AH N T IY"},
	{"EIGHTY", "EY1 T IY"}, {"NINETY", "N AY1 N T IY"},
};
/// The letters said one by one (DJ, BPM).
constexpr const char* kLetters[26] = {"EY", "B IY", "S IY", "D IY", "IY", "EH F", "JH IY", "EY CH", "AY", "JH EY", "K EY", "EH L", "EH M",
                                      "EH N", "OW", "P IY", "K Y UW", "AA R", "EH S", "T IY", "Y UW", "V IY", "D AH1 B AH L Y UW", "EH K S", "W AY", "Z IY"};

/// A rule: `match`, with `left` before it and `right` after it, is said `say`.
/// In the contexts: # one or more vowels, : any consonants (or none), ^ one consonant, . one
/// voiced consonant, % an ending (E ES ED ER ING ELY), & a sibilant, @ a consonant after which U
/// is OO, + E I or Y, a space the edge of the word.
struct Rule {
	const char *left, *match, *right, *say;
};
constexpr Rule kA[] = {
	{" ", "A", " ", "AH"}, {" ", "AR", "O", "AH R"}, {"", "AR", "#", "EH R"}, {"^", "AS", "#", "EY S"}, {"", "A", "WA", "AH"}, {"", "AW", "", "AO"},
	{"", "A", "^+#", "EY"}, {"#:", "ALLY", "", "AH L IY"}, {" ", "AL", "#", "AH L"}, {"#:", "AG", "E", "IH JH"}, {"", "A", "^+:#", "AE"},
	{" :", "A", "^+ ", "EY"}, {"", "A", "^%", "EY"}, {" ", "ARR", "", "AH R"}, {"", "ARR", "", "AE R"}, {" :", "AR", " ", "AA R"}, {"", "AR", " ", "ER"},
	{"", "AR", "", "AA R"}, {"", "AIR", "", "EH R"}, {"", "AI", "", "EY"}, {"", "AY", "", "EY"}, {"", "AU", "", "AO"}, {"#:", "AL", " ", "AH L"},
	{"#:", "ALS", " ", "AH L Z"}, {"", "ALK", "", "AO K"}, {"", "ALL", "", "AO L"}, {"", "AL", "^", "AO L"}, {" :", "ABLE", "", "EY B AH L"},
	{"", "ABLE", "", "AH B AH L"}, {"", "ANG", "+", "EY N JH"}, {"W", "A", "SH", "AA"}, {"", "A", "TION", "EY"}, {"#:", "A", " ", "AH"}, {"", "A", "", "AE"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kB[] = {{" ", "BE", "^#", "B IH"}, {" ", "BUS", "#", "B IH Z"}, {"", "BUIL", "", "B IH L"}, {"M", "B", " ", ""}, {"", "BB", "", "B"}, {"", "B", "", "B"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kC[] = {
	{" ", "CH", "^", "K"}, {"^E", "CH", "", "K"}, {"", "CH", "", "CH"}, {" S", "CI", "#", "S AY"}, {"", "CI", "A", "SH"}, {"", "CI", "O", "SH"}, {"", "CI", "EN", "SH"},
	{"", "CC", "+", "K S"}, {"", "C", "+", "S"}, {"", "CK", "", "K"}, {"", "COM", "%", "K AH M"}, {"", "CC", "", "K"}, {"", "C", "", "K"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kD[] = {
	{"#:", "DED", " ", "D IH D"}, {".E", "D", " ", "D"}, {"#:^E", "D", " ", "T"}, {" ", "DE", "^#", "D IH"}, {" ", "DOW", "", "D AW"}, {"", "DU", "A", "JH UW"},
	{"", "DG", "E", "JH"}, {"", "DD", "", "D"}, {"", "D", "", "D"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kE[] = {
	{"#:", "E", " ", ""}, {" :", "E", " ", "IY"}, {"#", "ED", " ", "D"}, {"T", "ED", " ", "IH D"}, {"D", "ED", " ", "IH D"}, {"#:", "E", "D ", ""}, {"", "EV", "ER", "EH V"},
	{"", "E", "^%", "IY"}, {"", "ERI", "#", "IY R IY"}, {"", "ERI", "", "EH R IH"}, {"#:", "ER", "#", "ER"}, {"", "ER", "#", "EH R"}, {"", "ER", "", "ER"}, {" ", "EVEN", "", "IY V AH N"},
	{"#:", "E", "W", ""}, {"@", "EW", "", "UW"}, {"", "EW", "", "Y UW"}, {"", "E", "O", "IY"}, {"#:&", "ES", " ", "IH Z"}, {"#:", "E", "S ", ""}, {"#:", "ELY", " ", "L IY"},
	{"#:", "EMENT", "", "M EH N T"}, {"", "EFUL", "", "F AH L"}, {"", "EE", "", "IY"}, {"", "EARN", "", "ER N"}, {" ", "EAR", "^", "ER"}, {"", "EAR", "", "IY R"}, {"", "EAD", "", "EH D"},
	{"#:", "EA", " ", "IY AH"}, {"", "EA", "SU", "EH"}, {"", "EA", "", "IY"}, {"", "EIGH", "", "EY"}, {"", "EI", "", "IY"}, {" ", "EYE", "", "AY"}, {"", "EY", "", "IY"},
	{"", "EU", "", "Y UW"}, {"#:^", "EL", " ", "AH L"}, {"#:^", "EN", " ", "AH N"}, {"#:^", "ET", " ", "AH T"}, {"", "E", "", "EH"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kF[] = {{"#:", "FUL", "", "F AH L"}, {"", "FF", "", "F"}, {"", "F", "", "F"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kG[] = {
	{"", "GIV", "", "G IH V"}, {" ", "G", "I^", "G"}, {"", "GE", "T", "G EH"}, {"SU", "GGES", "", "G JH EH S"}, {"", "GG", "", "G"}, {" ", "GN", "", "N"}, {" B#", "G", "", "G"},
	{"", "G", "+", "JH"}, {" ", "GH", "", "G"}, {"#", "GH", "", ""}, {"", "G", "", "G"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kH[] = {{" ", "HERE", "", "HH IY R"}, {" ", "HOUR", "", "AW ER"}, {"", "HOW", "", "HH AW"}, {"", "H", "#", "HH"}, {"", "H", "", ""}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kI[] = {
	{" ", "IN", "", "IH N"}, {" ", "I", " ", "AY"}, {"", "IN", "D", "AY N"}, {"", "IER", "", "IY ER"}, {"#:R", "IED", "", "IY D"}, {"", "IED", " ", "AY D"}, {"", "IEN", "", "IY EH N"},
	{"", "IE", "T", "AY EH"}, {" :", "I", "%", "AY"}, {" :", "IE", " ", "AY"}, {"", "I", "%", "IY"}, {"", "IE", "", "IY"}, {"", "I", "^+:#", "IH"}, {"", "IR", "#", "AY R"}, {"", "IZ", "%", "AY Z"}, {"", "IS", "%", "AY Z"},
	{"", "I", "D%", "AY"}, {"+^", "I", "^+", "IH"}, {"", "I", "T%", "AY"}, {"#:^", "I", "^+", "IH"}, {"", "I", "^+", "AY"}, {"", "IR", "", "ER"}, {"", "IGH", "", "AY"},
	{"", "ILD", "", "AY L D"}, {"", "IGN", " ", "AY N"}, {"", "IGN", "^", "AY N"}, {"", "IGN", "%", "AY N"}, {"", "IQUE", "", "IY K"}, {"", "I", " ", "IY"}, {"", "I", "", "IH"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kJ[] = {{"", "J", "", "JH"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kK[] = {{" ", "K", "N", ""}, {"", "KK", "", "K"}, {"", "K", "", "K"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kL[] = {{"", "LO", "C#", "L OW"}, {"", "LL", "", "L"}, {"#:^", "L", "%", "AH L"}, {"", "L", "", "L"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kM[] = {{"", "MOV", "", "M UW V"}, {"", "MM", "", "M"}, {"", "M", "", "M"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kN[] = {
	{"E", "NG", "+", "N JH"}, {"", "NG", "R", "NG G"}, {"", "NG", "#", "NG G"}, {"", "NGL", "%", "NG G AH L"}, {"", "NG", "", "NG"}, {"", "NK", "", "NG K"}, {" ", "NOW", " ", "N AW"},
	{"", "NN", "", "N"}, {"", "N", "", "N"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kO[] = {
	{"", "OF", " ", "AH V"}, {"", "OROUGH", "", "ER OW"}, {"#:", "OR", " ", "ER"}, {"#:", "ORS", " ", "ER Z"}, {"", "OR", "", "AO R"}, {"", "OW", "N ", "AW"}, {"", "OW", "", "OW"}, {"", "OV", "", "AH V"},
	{"", "O", "^%", "OW"}, {"", "O", "^EN", "OW"}, {"", "O", "^I#", "OW"}, {"", "OL", "D", "OW L"}, {"", "OUGHT", "", "AO T"}, {"", "OUGH", "", "AH F"}, {" ", "OU", "", "AW"}, {"H", "OU", "S#", "AW"},
	{"", "OUS", "", "AH S"}, {"", "OUR", "", "AO R"}, {"", "OULD", "", "UH D"}, {"^", "OU", "^L", "AH"}, {"", "OUP", "", "UW P"}, {"", "OU", "", "AW"}, {"", "OY", "", "OY"}, {"", "OING", "", "OW IH NG"},
	{"", "OI", "", "OY"}, {"", "OOR", "", "AO R"}, {"", "OOK", "", "UH K"}, {"", "OO", "", "UW"}, {"", "O", "E", "OW"}, {"", "O", " ", "OW"}, {"", "OA", "", "OW"}, {"C", "O", "N", "AA"}, {"", "O", "NG", "AO"},
	{" :^", "O", "N", "AA"}, {"I", "ON", "", "AH N"}, {"#:", "ON", " ", "AH N"}, {"#^", "ON", "", "AH N"}, {"", "O", "ST ", "OW"}, {"", "OF", "^", "AO F"}, {"", "OTHER", "", "AH DH ER"}, {"", "OSS", " ", "AO S"},
	{"#:^", "OM", "", "AH M"}, {"", "O", "", "AA"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kP[] = {{"", "PH", "", "F"}, {"", "POW", "", "P AW"}, {" ", "PS", "", "S"}, {"", "PP", "", "P"}, {"", "P", "", "P"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kQ[] = {{"", "QUAR", "", "K W AO R"}, {"", "QU", "", "K W"}, {"", "Q", "", "K"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kR[] = {{" ", "RE", "^#", "R IY"}, {" ", "RH", "", "R"}, {"", "RR", "", "R"}, {"", "R", "", "R"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kS[] = {
	{"", "SH", "", "SH"}, {"#", "SION", "", "ZH AH N"}, {"", "SOME", "", "S AH M"}, {"#", "SUR", "#", "ZH ER"}, {"", "SUR", "#", "SH ER"}, {"#", "SU", "#", "ZH UW"}, {"#", "SSU", "#", "SH UW"},
	{"#", "SED", " ", "Z D"}, {"#", "S", "#", "Z"}, {"^", "SION", "", "SH AH N"}, {"", "SSION", "", "SH AH N"}, {"", "SS", "", "S"}, {".", "S", " ", "Z"}, {"#:.E", "S", " ", "Z"}, {"#:^#", "S", " ", "S"}, {"U", "S", " ", "S"},
	{" :#", "S", " ", "Z"}, {" ", "SCH", "", "S K"}, {"", "S", "C+", ""}, {"#", "SM", "", "Z M"}, {"", "S", "", "S"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kT[] = {
	{"", "THER", "", "DH ER"}, {"", "TH", "", "TH"}, {"#:", "TED", " ", "T IH D"}, {"S", "TI", "#N", "CH"}, {"", "TI", "O", "SH"}, {"", "TI", "A", "SH"}, {"", "TIEN", "", "SH AH N"}, {"", "TUR", "#", "CH ER"},
	{"", "TU", "A", "CH UW"}, {"", "TCH", "", "CH"}, {"", "TT", "", "T"}, {"", "T", "", "T"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kU[] = {
	{" ", "UN", "I", "Y UW N"}, {" ", "UN", "", "AH N"}, {"@", "UR", "#", "UH R"}, {"", "UR", "#", "Y UH R"}, {"", "UR", "", "ER"}, {"", "U", "^ ", "AH"}, {"", "U", "^^", "AH"}, {"", "UY", "", "AY"}, {" G", "U", "#", ""},
	{"G", "U", "%", ""}, {"G", "U", "#", "W"}, {"#N", "U", "", "Y UW"}, {"@", "U", "", "UW"}, {"", "U", "", "Y UW"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kV[] = {{"", "VIEW", "", "V Y UW"}, {"", "VV", "", "V"}, {"", "V", "", "V"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kW[] = {
	{"", "WA", "S", "W AA"}, {"", "WA", "T", "W AA"}, {"", "WHOL", "", "HH OW L"}, {"", "WHO", "", "HH UW"}, {"", "WH", "", "W"}, {"", "WAR", "", "W AO R"}, {"", "WOR", "^", "W ER"}, {"", "WR", "", "R"},
	{"", "W", "", "W"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kX[] = {{" ", "X", "", "Z"}, {"", "X", "", "K S"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kY[] = {
	{"", "YOUNG", "", "Y AH NG"}, {" ", "YOU", "", "Y UW"}, {" ", "Y", "", "Y"}, {"#:^", "Y", " ", "IY"}, {"#:^", "Y", "I", "IY"}, {" :", "Y", " ", "AY"}, {" :", "Y", "#", "AY"}, {" :", "Y", "^+:#", "IH"}, {" :", "Y", "^#", "AY"},
	{"", "Y", "", "IH"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr Rule kZ[] = {{"", "ZZ", "", "Z"}, {"", "Z", "", "Z"}, {nullptr, nullptr, nullptr, nullptr}};
constexpr const Rule* kRules[26] = {kA, kB, kC, kD, kE, kF, kG, kH, kI, kJ, kK, kL, kM, kN, kO, kP, kQ, kR, kS, kT, kU, kV, kW, kX, kY, kZ};
// clang-format on

inline bool vowelLetter(char c) { return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U' || c == 'Y'; }
inline bool consonantLetter(char c) { return c >= 'A' && c <= 'Z' && !vowelLetter(c); }
inline bool voicedLetter(char c) { return c && std::strchr("BDVGJLMNRWZ", c) != nullptr; }

/// `pat` before place `i` of `w` (a space at each end), read from its right.
inline bool leftIs(const std::string& w, int i, const char* pat) {
	i--;
	for (int k = static_cast<int>(std::strlen(pat)) - 1; k >= 0; k--) {
		const char c = i >= 0 ? w[static_cast<size_t>(i)] : ' ';
		const char c1 = i >= 1 ? w[static_cast<size_t>(i - 1)] : ' ';
		switch (pat[k]) {
			case ' ':
				if (c != ' ' && c != '\'')
					return false;
				break;
			case '#':
				if (!vowelLetter(c))
					return false;
				while (i >= 0 && vowelLetter(w[static_cast<size_t>(i)]))
					i--;
				break;
			case ':':
				while (i >= 0 && consonantLetter(w[static_cast<size_t>(i)]))
					i--;
				break;
			case '^':
				if (!consonantLetter(c))
					return false;
				i--;
				break;
			case '.':
				if (!voicedLetter(c))
					return false;
				i--;
				break;
			case '+':
				if (c != 'E' && c != 'I' && c != 'Y')
					return false;
				i--;
				break;
			case '&':
				if (c == 'H' && (c1 == 'C' || c1 == 'S'))
					i -= 2;
				else if (c && std::strchr("SCGZXJ", c))
					i--;
				else
					return false;
				break;
			case '@':
				if (c == 'H' && (c1 == 'T' || c1 == 'C' || c1 == 'S'))
					i -= 2;
				else if (c && std::strchr("TSRDLZNJ", c))
					i--;
				else
					return false;
				break;
			default:
				if (c != pat[k])
					return false;
				i--;
				break;
		}
	}
	return true;
}
/// `pat` from place `i` of `w`.
inline bool rightIs(const std::string& w, int i, const char* pat) {
	const int n = static_cast<int>(w.size());
	auto at = [&](int k) { return k >= 0 && k < n ? w[static_cast<size_t>(k)] : ' '; };
	for (; *pat; pat++) {
		const char c = at(i);
		switch (*pat) {
			case ' ':
				if (c != ' ' && c != '\'')
					return false;
				break;
			case '#':
				if (!vowelLetter(c))
					return false;
				while (vowelLetter(at(i)))
					i++;
				break;
			case ':':
				while (consonantLetter(at(i)))
					i++;
				break;
			case '^':
				if (!consonantLetter(c))
					return false;
				i++;
				break;
			case '.':
				if (!voicedLetter(c))
					return false;
				i++;
				break;
			case '+':
				if (c != 'E' && c != 'I' && c != 'Y')
					return false;
				i++;
				break;
			case '%':  // an ending
				if (c == 'E') {
					const char d = at(i + 1);
					if (d == 'L' && at(i + 2) == 'Y')
						i += 3;
					else if (d == 'R' || d == 'S' || d == 'D')
						i += 2;
					else if (!vowelLetter(d) && d != ' ')
						return false;
					else
						i++;
				}
				else if (c == 'I' && at(i + 1) == 'N' && at(i + 2) == 'G')
					i += 3;
				else
					return false;
				break;
			default:
				if (c != *pat)
					return false;
				i++;
				break;
		}
	}
	return true;
}

inline const char* known(const std::string& w) {
	for (const WordDef& k : kKnown)
		if (w == k.word)
			return k.arpa;
	for (const WordDef& k : kWords)
		if (w == k.word && (w.size() > 1 || w == "I"))
			return k.arpa;
	int a = 0, b = kMisreadCount - 1;
	while (a <= b) {
		const int m = (a + b) / 2, c = std::strcmp(w.c_str(), kMisread[m].word);
		if (c == 0)
			return kMisread[m].arpa;
		(c < 0 ? b : a) = c < 0 ? m - 1 : m + 1;
	}
	return nullptr;
}
inline bool ends(const std::string& w, const char* e) {
	const size_t n = std::strlen(e);
	return w.size() > n && w.compare(w.size() - n, n, e) == 0;
}
/// The phoneme a text of phonemes ends on ("" = none).
inline std::string lastOf(const std::string& arpa) {
	const size_t k = arpa.rfind(' ');
	std::string p = k == std::string::npos ? arpa : arpa.substr(k + 1);
	while (!p.empty() && p.back() >= '0' && p.back() <= '9')
		p.pop_back();
	return p;
}
/// The word `w` (capitals) by the rules, no stress marked.
inline std::string byRule(const std::string& w) {
	std::string out, s = " " + w + " ";
	int i = 1;
	const int n = static_cast<int>(s.size());
	while (i < n - 1) {
		const char c = s[static_cast<size_t>(i)];
		if (c < 'A' || c > 'Z') {
			i++;
			continue;
		}
		int step = 1;
		for (const Rule* r = kRules[c - 'A']; r->match; r++) {
			const int len = static_cast<int>(std::strlen(r->match));
			if (s.compare(static_cast<size_t>(i), static_cast<size_t>(len), r->match) != 0 || !leftIs(s, i, r->left) || !rightIs(s, i + len, r->right))
				continue;
			// OFFICE: the second F is the same F.
			const bool twice = i > 1 && s[static_cast<size_t>(i - 1)] == c && consonantLetter(c) && lastOf(out) == r->say;
			if (*r->say && !twice) {
				if (!out.empty())
					out += ' ';
				out += r->say;
			}
			step = len;
			break;
		}
		i += step;
	}
	auto turn = [&](const char* from, const char* to) {
		for (size_t k = 0; (k = out.find(from, k)) != std::string::npos;)
			out.replace(k, std::strlen(from), to);
	};
	turn("IH AH", "IY AH");  // MEDIA, STADIUM
	turn("IH OW", "IY OW");
	if (w.find("NK") != std::string::npos || w.find("NCT") != std::string::npos || w.find("NX") != std::string::npos)
		turn("N K", "NG K");
	if (ends(w, "IES") || ends(w, "OS") || ends(w, "EAS") || ends(w, "OES"))
		if (lastOf(out) == "S")
			out.back() = 'Z';
	return out;
}
/// A word of the list with an ending (DREAMS, MOVING, LOUDEST...). "" = not one.
inline std::string withEnding(const std::string& w) {
	auto stem = [](const std::string& s) -> const char* {
		if (const char* k = known(s))
			return k;
		if (const char* k = known(s + "E"))
			return k;
		if (s.size() > 3 && s[s.size() - 1] == s[s.size() - 2])
			return known(s.substr(0, s.size() - 1));
		return nullptr;
	};
	auto oneOf = [](const std::string& p, const char* list) { return !p.empty() && std::strstr(list, (" " + p + " ").c_str()) != nullptr; };
	if (ends(w, "'S") || (ends(w, "S") && !ends(w, "SS"))) {
		const std::string s = w.substr(0, w.size() - (ends(w, "'S") ? 2 : 1));
		const char* k = known(s);
		if (!k && ends(s, "E"))
			k = known(s.substr(0, s.size() - 1));
		if (k) {
			const std::string l = lastOf(k);
			return std::string(k) + (oneOf(l, " S Z SH ZH CH JH ") ? " IH Z" : oneOf(l, " P T K F TH ") ? " S" : " Z");
		}
	}
	if (ends(w, "ING") && w.size() > 5)
		if (const char* k = stem(w.substr(0, w.size() - 3)))
			return std::string(k) + " IH NG";
	if (ends(w, "IN'") && w.size() > 5)
		if (const char* k = stem(w.substr(0, w.size() - 3)))
			return std::string(k) + " IH N";
	if (ends(w, "ED") && w.size() > 4)
		if (const char* k = stem(w.substr(0, w.size() - 2))) {
			const std::string l = lastOf(k);
			return std::string(k) + (oneOf(l, " T D ") ? " IH D" : oneOf(l, " P K F TH S SH CH ") ? " T" : " D");
		}
	if (ends(w, "EST") && w.size() > 5)
		if (const char* k = stem(w.substr(0, w.size() - 3)))
			return std::string(k) + " AH S T";
	if (ends(w, "ER") && w.size() > 4)
		if (const char* k = stem(w.substr(0, w.size() - 2)))
			return std::string(k) + " ER";
	if (ends(w, "LY") && w.size() > 4)
		if (const char* k = known(w.substr(0, w.size() - 2)))
			return std::string(k) + " L IY";
	return "";
}
/// Which vowel of a word read by the rules is stressed (est.): the one before -TION, -IC, -ITY; the second after a
/// prefix; else the first.
inline void stress(Unit& u, const std::string& w) {
	int v[Unit::kMax], n = 0;
	for (int i = 0; i < u.n; i++) {
		u.loud[i] = 0;
		if (vowelKind(u.ph[i]))
			v[n++] = i;
	}
	if (n == 0)
		return;
	int at = 0;
	if (n >= 2 && (ends(w, "TION") || ends(w, "SION") || ends(w, "IC") || ends(w, "ICS")))
		at = n - 2;
	else if (n >= 3 && (ends(w, "ITY") || ends(w, "ICAL") || ends(w, "OLOGY") || ends(w, "ETY")))
		at = n - 3;
	else if (n >= 2) {
		static const char* const kPre[] = {"AB", "AC", "AD", "AF", "AG", "AL", "AP", "AR", "AS", "AT", "BE", "COM", "CON", "DE", "DIS", "EN", "EX", "IM", "IN", "RE", "UN", "PRE", "PRO", "SUB", "TRANS"};
		const char* first = kPhonemes[u.ph[v[0]]].name;
		const bool weak = !std::strcmp(first, "AH") || !std::strcmp(first, "IH");
		for (const char* p : kPre)
			if (weak && w.compare(0, std::strlen(p), p) == 0 && w.size() > std::strlen(p) + 3)
				at = 1;
	}
	u.loud[v[at]] = 1;
}

/// A word (capitals, an apostrophe at most) as it is said.
inline Unit wordOf(const std::string& w) {
	if (const char* k = known(w))
		return unitOf(k);
	{
		const std::string e = withEnding(w);
		if (!e.empty())
			return unitOf(e.c_str());
	}
	bool any = false;
	for (char c : w)
		any = any || vowelLetter(c);
	if ((!any && w.size() <= 5) || w.size() == 1) {  // DJ, BPM: its letters
		std::string s;
		for (char c : w)
			if (c >= 'A' && c <= 'Z')
				s += (s.empty() ? "" : " ") + std::string(kLetters[c - 'A']);
		Unit u = unitOf(s.c_str());
		for (int i = u.n - 1, last = 1; i >= 0; i--)  // the last letter is the stressed one
			if (vowelKind(u.ph[i])) {
				u.loud[i] = static_cast<uint8_t>(last);
				last = 0;
			}
		return u;
	}
	Unit u = unitOf(byRule(w).c_str());
	stress(u, w);
	return u;
}

/// A number in words: 0 to 99 as one says it, three digits as a machine's name (303, 140), four by pairs.
inline void numberWords(const std::string& d, std::vector<std::string>& out) {
	static const char* const kOnes[20] = {"ZERO", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN", "ELEVEN", "TWELVE", "THIRTEEN", "FOURTEEN", "FIFTEEN", "SIXTEEN", "SEVENTEEN", "EIGHTEEN", "NINETEEN"};
	static const char* const kTens[10] = {"", "", "TWENTY", "THIRTY", "FORTY", "FIFTY", "SIXTY", "SEVENTY", "EIGHTY", "NINETY"};
	auto two = [&](int v) {
		if (v < 20)
			out.push_back(kOnes[v]);
		else {
			out.push_back(kTens[v / 10]);
			if (v % 10)
				out.push_back(kOnes[v % 10]);
		}
	};
	auto pair = [&](int v) {  // after others: 05 is "oh five"
		if (v < 10) {
			out.push_back("OH");
			out.push_back(kOnes[v]);
		}
		else
			two(v);
	};
	const size_t n = d.size();
	const int v = n <= 4 ? std::atoi(d.c_str()) : 0;
	if (n > 4 || (n > 1 && d[0] == '0'))
		for (char c : d)
			out.push_back(kOnes[c - '0']);
	else if (n <= 2)
		two(v);
	else if (n == 3) {
		out.push_back(kOnes[v / 100]);
		if (v % 100)
			pair(v % 100);
		else
			out.push_back("HUNDRED");
	}
	else if (v % 1000 == 0) {
		out.push_back(kOnes[v / 1000]);
		out.push_back("THOUSAND");
	}
	else if (v / 100 % 10 == 0) {  // 2026: two thousand twenty six
		out.push_back(kOnes[v / 1000]);
		out.push_back("THOUSAND");
		two(v % 100);
	}
	else {
		two(v / 100);
		if (v % 100)
			pair(v % 100);
		else
			out.push_back("HUNDRED");
	}
}

/// A word of a text, as it is written and as it is said.
struct Said {
	std::string text;
	Unit unit;
	bool longer = false;  // "~": the vowel before, a note more
};
/// The words of `text`.
inline std::vector<Said> read(const std::string& text) {
	std::vector<Said> out;
	auto add = [&](const std::string& shown, const Unit& u) {
		if (u.n > 0) {
			Said s;
			s.text = shown;
			s.unit = u;
			out.push_back(s);
		}
	};
	// The letters: capitals, the accents of Latin-1 taken off.
	std::string t;
	for (size_t i = 0; i < text.size(); i++) {
		const unsigned char c = static_cast<unsigned char>(text[i]);
		if (c == 0xC3 && i + 1 < text.size()) {
			static const char* const kPlain = "AAAAAAACEEEEIIIIDNOOOOO.OUUUUY.SAAAAAAACEEEEIIIIDNOOOOO.OUUUUY.Y";
			t += kPlain[(static_cast<unsigned char>(text[++i]) - 0x80) & 63];
		}
		else if (c == 0xE2 && i + 2 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0x80) {  // a typographic apostrophe or dash
			const unsigned char k = static_cast<unsigned char>(text[i + 2]);
			t += k == 0x98 || k == 0x99 ? '\'' : ' ';
			i += 2;
		}
		else if (c >= 0x80)
			t += ' ';
		else
			t += c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : static_cast<char>(c);
	}
	size_t i = 0;
	while (i < t.size()) {
		const char c = t[i];
		if (c == '[') {  // the phonemes themselves
			size_t e = t.find(']', i);
			if (e == std::string::npos)
				e = t.size();
			std::string p = t.substr(i + 1, e - i - 1);
			for (char& x : p)
				if (!((x >= 'A' && x <= 'Z') || (x >= '0' && x <= '2')))
					x = ' ';
			std::string shown;
			for (char x : p)
				if (x >= 'A' && x <= 'Z')
					shown += x;
			add(shown, unitOf(p.c_str()));
			i = e + 1;
		}
		else if (c == '~') {
			if (!out.empty()) {
				Said s;
				s.text = "~";
				s.longer = true;
				out.push_back(s);
			}
			i++;
		}
		else if (c >= '0' && c <= '9') {
			size_t e = i;
			while (e < t.size() && t[e] >= '0' && t[e] <= '9')
				e++;
			std::vector<std::string> w;
			numberWords(t.substr(i, e - i), w);
			for (const std::string& x : w)
				add(x, wordOf(x));
			i = e;
		}
		else if (c >= 'A' && c <= 'Z') {
			size_t e = i;
			std::string w;                    // the hyphens taken out: "ma-chine"
			std::vector<std::string> part(1);  // and what stands between them
			while (e < t.size() && ((t[e] >= 'A' && t[e] <= 'Z') || t[e] == '\'' || (t[e] == '-' && e + 1 < t.size() && t[e + 1] >= 'A' && t[e + 1] <= 'Z'))) {
				if (t[e] == '-')
					part.emplace_back();
				else {
					w += t[e];
					part.back() += t[e];
				}
				e++;
			}
			while (!w.empty() && w.back() == '\'' && !ends(w, "IN'"))
				w.pop_back();
			bool each = part.size() > 1 && !known(w);
			for (const std::string& x : part)
				each = each && known(x) != nullptr;
			if (each)  // "free-party": two words
				for (const std::string& x : part)
					add(x, wordOf(x));
			else if (!w.empty())
				add(w, wordOf(w));
			i = e;
		}
		else
			i++;
	}
	return out;
}

}  // namespace spelling
}  // namespace voix
