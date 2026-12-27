#pragma once
// (2026-12-24, familles) A LONG LIST ON ONE ENCODER, BY FAMILIES: one rule for every
// machine, the one the inserts had (core/Insert.hpp insertWalk).
//
//   turn            the next choice of the same family; past its last, the first of the
//                   next family; at the two ends of the list, it stays
//   Shift + turn    the next / the previous family, on its first choice
//
// The number saved (params, locks, scenes, patches, seeds of GEN) never moves: only the
// ORDER of the walk and what is shown. In a family the choices come by number, so a new
// one at the end of an enum takes its place in the family its table gives it.
//
// Two ways to say the families of a list:
//  - a function of the machine's enum (RACINE, SPORE, BRUME, CANOPEE, EPINE, ROSEE, the
//    inserts, the buses), a switch that names each engine under its family, then
//      constexpr auto kEngineFam = families::tableOf<E_COUNT>(familyOfEngine, kFamilyNames);
//      static_assert(kEngineFam.complete(), "an engine without a family");
//    a new engine is one `case` more; without it, nothing compiles;
//  - a vocabulary of names, for the lists many machines share in their own order (the
//    filters, the styles of GEN): kFilterWords, kStyleWords; with
//      static_assert(families::covers(families::kFilterVocab, kSteps), "a filter without a family");
// Pure C++17, nothing allocated, no table to build: the audio thread's.
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace core {
namespace families {

constexpr int kMax = 256;      // the choices of a list, at most (lot 6: the inserts passed 128)
constexpr int kLongList = 16;  // up to here a list stays one row, without families

struct List {
	const uint8_t* fam = nullptr;  // choice -> family
	int count = 0;
	int families = 0;
	const char* const* names = nullptr;  // the families (<= 8 characters), in the order of Shift
	bool valid(int i) const { return i >= 0 && i < count; }
	int family(int i) const { return valid(i) ? fam[i] : 0; }
	const char* name(int i) const { return valid(i) ? names[fam[i]] : ""; }
};

/// Every choice has a family of the list, and no family is empty.
template <int N>
constexpr bool complete(const uint8_t (&of)[N], int families) {
	if (N > kMax)
		return false;
	for (int i = 0; i < N; i++)
		if (of[i] >= families)
			return false;
	for (int f = 0; f < families; f++) {
		bool any = false;
		for (int i = 0; i < N; i++)
			any = any || of[i] == f;
		if (!any)
			return false;
	}
	return true;
}
template <int N, int F>
constexpr List listOf(const uint8_t (&of)[N], const char* const (&names)[F]) {
	return List{of, N, F, names};
}

/// The families given by a function of the enum (a switch: `case F_MOOG: ... return AN;`,
/// NO_FAMILY for what it does not name): the order of the enum does not matter to it.
constexpr uint8_t NO_FAMILY = 255;
template <int N>
struct Table {
	uint8_t fam[N] = {};
	int families = 0;
	const char* const* names = nullptr;
	constexpr bool complete() const { return families::complete(fam, families); }
	constexpr List list() const { return List{fam, N, families, names}; }
};
template <int N, int F>
constexpr Table<N> tableOf(uint8_t (*familyOf)(int), const char* const (&names)[F]) {
	Table<N> t;
	for (int i = 0; i < N; i++)
		t.fam[i] = familyOf(i);
	t.families = F;
	t.names = names;
	return t;
}

struct All {
	bool operator()(int) const { return true; }
};
/// The first choice of family `f`, -1 = none (`ok`: the choices that can be taken now).
template <class Ok = All>
int firstOf(const List& l, int f, Ok ok = Ok()) {
	for (int i = 0; i < l.count; i++)
		if (l.fam[i] == f && ok(i))
			return i;
	return -1;
}
template <class Ok = All>
int lastOf(const List& l, int f, Ok ok = Ok()) {
	for (int i = l.count - 1; i >= 0; i--)
		if (l.fam[i] == f && ok(i))
			return i;
	return -1;
}
/// Shift + a turn: the first choice of the next (d > 0) or previous family; `i` at the ends.
template <class Ok = All>
int jump(const List& l, int i, int d, Ok ok = Ok()) {
	if (!l.valid(i))
		return i;
	const int dir = d > 0 ? 1 : -1;
	for (int f = l.fam[i] + dir; f >= 0 && f < l.families; f += dir) {
		const int to = firstOf(l, f, ok);
		if (to >= 0)
			return to;
	}
	return i;
}
/// A turn: the next choice of the walk, one a turn event; `i` at the ends.
template <class Ok = All>
int step(const List& l, int i, int d, Ok ok = Ok()) {
	if (!l.valid(i))
		return i;
	const int dir = d > 0 ? 1 : -1;
	for (int k = i + dir; k >= 0 && k < l.count; k += dir)
		if (l.fam[k] == l.fam[i] && ok(k))
			return k;
	for (int f = l.fam[i] + dir; f >= 0 && f < l.families; f += dir) {
		const int to = dir > 0 ? firstOf(l, f, ok) : lastOf(l, f, ok);
		if (to >= 0)
			return to;
	}
	return i;
}
/// The encoder: `family` = Shift held.
template <class Ok = All>
int turn(const List& l, int i, int delta, bool family, Ok ok = Ok()) {
	return delta == 0 ? i : family ? jump(l, i, delta, ok) : step(l, i, delta, ok);
}
/// "ANALOG 3/11": the family of choice `i` and its place in it.
inline void placeText(const List& l, int i, char* out, size_t size) {
	int at = 0, n = 0;
	for (int k = 0; l.valid(i) && k < l.count; k++)
		if (l.fam[k] == l.fam[i]) {
			n++;
			at += k <= i;
		}
	std::snprintf(out, size, "%s %d/%d", l.name(i), at, n);
}

// --- the vocabularies: a list known by the names of its choices --------------------------
struct Word {
	const char* w;
	uint8_t fam;
};
struct Vocab {
	const Word* words;
	int count;
	const char* const* names;
	int families;
	bool own;  // the first choice is the machine's own (TONE, ORIG, OFF...): family 0, any name
};
/// `s` up to its end or a '|', against the whole word `w` (ended by '*': any word that starts so).
constexpr bool sameWord(const char* s, const char* w) {
	while (*w && *s == *w) {
		s++;
		w++;
	}
	if (*w == '*')
		return true;
	return !*w && (!*s || *s == '|');
}
constexpr int familyOfWord(const Vocab& v, const char* s) {
	for (int k = 0; k < v.count; k++)
		if (sameWord(s, v.words[k].w))
			return v.words[k].fam;
	return -1;
}
/// The word after `s` in "A|B|C", nullptr = none.
constexpr const char* nextWord(const char* s) {
	while (*s && *s != '|')
		s++;
	return *s ? s + 1 : nullptr;
}
/// Every name of "A|B|C" is in the vocabulary.
constexpr bool covers(const Vocab& v, const char* steps) {
	int i = 0;
	for (const char* s = steps; s; s = nextWord(s), i++)
		if (!(v.own && i == 0) && familyOfWord(v, s) < 0)
			return false;
	return i <= kMax;
}
template <int N>
constexpr bool covers(const Vocab& v, const char* const (&names)[N]) {
	for (int i = 0; i < N; i++)
		if (!(v.own && i == 0) && familyOfWord(v, names[i]) < 0)
			return false;
	return N <= kMax;
}
/// The families of a list known by its names, worked out when it is asked for.
struct Named {
	uint8_t fam[kMax];
	List list;
	bool ok = false;
	/// `nameAt(i)`: the name of choice i (whole, or up to a '|').
	template <class NameAt>
	bool take(const Vocab& v, int count, NameAt nameAt) {
		ok = false;
		if (count <= kLongList || count > kMax)
			return false;
		for (int i = 0; i < count; i++) {
			const char* s = nameAt(i);
			int f = s ? familyOfWord(v, s) : -1;
			if (f < 0 && i == 0 && v.own)
				f = 0;
			if (f < 0)
				return false;
			fam[i] = static_cast<uint8_t>(f);
		}
		list = List{fam, count, v.families, v.names};
		return ok = true;
	}
	bool takeSteps(const Vocab& v, const char* steps) {
		const char* at[kMax];
		int n = 0;
		for (const char* s = steps; s && *s; s = nextWord(s)) {
			if (n >= kMax)
				return ok = false;
			at[n++] = s;
		}
		return take(v, n, [&](int i) { return at[i]; });
	}
	Named() = default;
	Named(const Named&) = delete;  // `list` points into it
	Named& operator=(const Named&) = delete;
};

// --- the filters ----------------------------------------------------------------------------
enum FilterFamily : uint8_t { FF_OWN, FF_ANALOG, FF_DIRTY, FF_CLEAN, FF_VOX, FF_COUNT };
constexpr const char* kFilterFamilies[FF_COUNT] = {"OWN", "ANALOG", "DIRTY", "CLEAN", "COMB VOX"};
constexpr Word kFilterWords[] = {
	{"LADDER", FF_ANALOG}, {"303", FF_ANALOG}, {"DIODE", FF_ANALOG}, {"MINIMOOG", FF_ANALOG}, {"SEM", FF_ANALOG}, {"JUPITER", FF_ANALOG},
	{"PROPHET", FF_ANALOG}, {"POLYSIX", FF_ANALOG}, {"ODYSSEY", FF_ANALOG}, {"LOPASS G", FF_ANALOG}, {"LPG", FF_ANALOG}, {"BELGRAD", FF_ANALOG}, {"SYNTHI", FF_ANALOG},
	{"MS-20", FF_DIRTY}, {"POLIVOKS", FF_DIRTY}, {"WASP", FF_DIRTY}, {"SCREAM", FF_DIRTY},
	{"LP 12", FF_CLEAN}, {"LP 24", FF_CLEAN}, {"HP 12", FF_CLEAN}, {"HP 24", FF_CLEAN}, {"BP 12", FF_CLEAN}, {"BP", FF_CLEAN}, {"BANDPASS", FF_CLEAN},
	{"CLEAN 12", FF_CLEAN}, {"CLEAN 24", FF_CLEAN}, {"LP12", FF_CLEAN}, {"HP12", FF_CLEAN}, {"BP12", FF_CLEAN}, {"NOTCH", FF_CLEAN}, {"MORPH", FF_CLEAN},
	{"COMB", FF_VOX}, {"COMB+", FF_VOX}, {"COMB-", FF_VOX}, {"FORMANT", FF_VOX}, {"PS FORMT", FF_VOX}, {"VOWEL", FF_VOX}};
constexpr Vocab kFilterVocab{kFilterWords, static_cast<int>(sizeof(kFilterWords) / sizeof(kFilterWords[0])), kFilterFamilies, FF_COUNT, true};

// --- the styles of GEN ------------------------------------------------------------------------
enum StyleFamily : uint8_t { SF_FREE, SF_PSY, SF_HARD, SF_ACID, SF_CLUB, SF_BREAKS, SF_CHILL, SF_GROOVE, SF_WORLD, SF_COUNT };
constexpr const char* kStyleFamilies[SF_COUNT] = {"FREE", "PSY", "HARD", "ACID", "CLUB", "BREAKS", "CHILL", "GROOVE", "WORLD"};
constexpr Word kStyleWords[] = {
	{"FREE", SF_FREE},
	{"PSY", SF_PSY}, {"PSY LEAD", SF_PSY}, {"PSY ROLL", SF_PSY}, {"PSYFULL", SF_PSY}, {"GOA", SF_PSY}, {"GOA BS", SF_PSY}, {"FULL-ON", SF_PSY}, {"DARKPSY", SF_PSY},
	{"DKPSY BS", SF_PSY}, {"DARK", SF_PSY}, {"HI-TECH", SF_PSY}, {"HITECH", SF_PSY}, {"HITEC BS", SF_PSY}, {"FOREST", SF_PSY}, {"TRANCE", SF_PSY}, {"PROG", SF_PSY},
	{"ROLLING", SF_PSY}, {"GALLOP", SF_PSY}, {"OFFBEAT", SF_PSY},
	{"TEKNO", SF_HARD}, {"TEK PUMP", SF_HARD}, {"HARDTEK", SF_HARD}, {"HRDTECHN", SF_HARD}, {"HARDTECH", SF_HARD}, {"HARDCORE", SF_HARD}, {"HCSTROBE", SF_HARD},
	{"HARD", SF_HARD}, {"HARDSTYL", SF_HARD}, {"TRIBE", SF_HARD}, {"INDUS", SF_HARD}, {"EBM", SF_HARD}, {"BOUNCE", SF_HARD}, {"KICKBASS", SF_HARD}, {"RUMBLE", SF_HARD},
	{"FACTORY", SF_HARD}, {"VOID", SF_HARD},
	{"ACID", SF_ACID}, {"ACID WOB", SF_ACID}, {"MENTAL", SF_ACID}, {"ACIDCORE", SF_ACID}, {"TRIBACID", SF_ACID}, {"ACIDSCR", SF_ACID},
	{"TECHNO", SF_CLUB}, {"MINIMAL", SF_CLUB}, {"DUBTECH", SF_CLUB}, {"HOUSE", SF_CLUB}, {"HOUSE LD", SF_CLUB}, {"DISCO", SF_CLUB}, {"GARAGE", SF_CLUB}, {"ELECTRO", SF_CLUB},
	{"SYNTH", SF_CLUB}, {"UKFUNKY", SF_CLUB}, {"JERSEY", SF_CLUB}, {"POLY", SF_CLUB}, {"EUCLID", SF_CLUB}, {"LABY", SF_CLUB}, {"ARPEGGIO", SF_CLUB},
	{"DNB", SF_BREAKS}, {"BREAKS", SF_BREAKS}, {"DUBSTEP", SF_BREAKS}, {"REESE", SF_BREAKS}, {"TRAP", SF_BREAKS}, {"DRILL", SF_BREAKS}, {"PHONK", SF_BREAKS},
	{"BOOMBAP", SF_BREAKS}, {"HIPHOP", SF_BREAKS}, {"TRIPHOP", SF_BREAKS}, {"IDM", SF_BREAKS}, {"GLITCH", SF_BREAKS},
	{"PSYCHILL", SF_CHILL}, {"PSYCH BS", SF_CHILL}, {"CHILL", SF_CHILL}, {"AMBIENT", SF_CHILL}, {"AMBCRY", SF_CHILL}, {"AMB TIDE", SF_CHILL}, {"DOWNTMPO", SF_CHILL},
	{"DOWNT BS", SF_CHILL}, {"DUB", SF_CHILL}, {"DUBDRIFT", SF_CHILL}, {"REGGAE", SF_CHILL}, {"LO-FI", SF_CHILL}, {"LOFI", SF_CHILL}, {"DEEP", SF_CHILL}, {"DAWN", SF_CHILL},
	{"SHIMMER", SF_CHILL}, {"RISE", SF_CHILL}, {"CHOIR", SF_CHILL}, {"BREATH", SF_CHILL}, {"BELLS", SF_CHILL},
	{"FUNK", SF_GROOVE}, {"FUNK LD", SF_GROOVE}, {"JAZZ", SF_GROOVE}, {"SWING", SF_GROOVE}, {"WALKING", SF_GROOVE}, {"CLASSIC", SF_GROOVE}, {"ORCHESTR", SF_GROOVE},
	{"SONG", SF_GROOVE}, {"RIFF", SF_GROOVE},
	{"WORLD", SF_WORLD}, {"ORIENT", SF_WORLD}, {"LATIN", SF_WORLD}, {"AFRO", SF_WORLD}, {"AFROHOUS", SF_WORLD}, {"AMAPIANO", SF_WORLD}, {"GQOM", SF_WORLD},
	{"KWAITO", SF_WORLD}, {"BAILE", SF_WORLD}, {"REGGAETN", SF_WORLD}};
constexpr Vocab kStyleVocab{kStyleWords, static_cast<int>(sizeof(kStyleWords) / sizeof(kStyleWords[0])), kStyleFamilies, SF_COUNT, false};

// --- the wavetables of ONDE ---------------------------------------------------------------------
enum TableFamily : uint8_t { TF_WAVES, TF_VOICES, TF_METAL, TF_FM, TF_STRINGS, TF_DIGITAL, TF_NOISE, TF_USER, TF_GEN, TF_COUNT };
constexpr const char* kTableFamilies[TF_COUNT] = {"WAVES", "VOICES", "METAL", "FM", "STRINGS", "DIGITAL", "NOISE", "USER", "GEN DRAWN"};
constexpr Word kTableWords[] = {
	{"ANALOG", TF_WAVES}, {"PWM", TF_WAVES}, {"SYNC", TF_WAVES}, {"SUB", TF_WAVES}, {"REESE", TF_WAVES}, {"HOOVER", TF_WAVES}, {"ACID", TF_WAVES}, {"SAW+OCT", TF_WAVES},
	{"VOWELS", TF_VOICES}, {"CHOIR", TF_VOICES}, {"GROWL", TF_VOICES}, {"VOX AH", TF_VOICES}, {"VOX OO", TF_VOICES},
	{"METAL", TF_METAL}, {"BELLS", TF_METAL}, {"GLASS", TF_METAL}, {"BARS", TF_METAL}, {"GONG", TF_METAL},
	{"FM", TF_FM}, {"FM 3:1", TF_FM}, {"FM BELL", TF_FM},
	{"STRINGS", TF_STRINGS}, {"ORGAN", TF_STRINGS}, {"WARMPAD", TF_STRINGS}, {"PLUCK", TF_STRINGS},
	{"FOLD", TF_DIGITAL}, {"DIGITAL", TF_DIGITAL}, {"COMB", TF_DIGITAL}, {"GRIT", TF_DIGITAL},
	{"AIR", TF_NOISE}, {"NOISE", TF_NOISE}, {"DIGI NZ", TF_NOISE},
	{"USER 1", TF_USER}, {"USER 2", TF_USER}, {"USER 3", TF_USER}, {"USER 4", TF_USER}, {"USER 5", TF_USER}, {"USER 6", TF_USER}, {"USER 7", TF_USER}, {"USER 8", TF_USER},
	{"GEN 1", TF_GEN}, {"GEN 2", TF_GEN}, {"DRAWN", TF_GEN}};
constexpr Vocab kTableVocab{kTableWords, static_cast<int>(sizeof(kTableWords) / sizeof(kTableWords[0])), kTableFamilies, TF_COUNT, false};

// --- what RECOLTE records -----------------------------------------------------------------------
enum TapFamily : uint8_t { PF_MASTER, PF_SLOTS, PF_CHIN, PF_CHFX, PF_TRACKS, PF_BUSES, PF_COUNT };
constexpr const char* kTapFamilies[PF_COUNT] = {"MASTER", "SLOTS", "CH IN", "CH FX", "RECOLTE", "BUSES"};
constexpr Word kTapWords[] = {
	{"master*", PF_MASTER}, {"jacks", PF_MASTER}, {"slot *", PF_SLOTS},
	{"Core ch 1 in", PF_CHIN}, {"Core ch 2 in", PF_CHIN}, {"Core ch 3 in", PF_CHIN}, {"Core ch 4 in", PF_CHIN},
	{"Core ch 5 in", PF_CHIN}, {"Core ch 6 in", PF_CHIN}, {"Core ch 7 in", PF_CHIN}, {"Core ch 8 in", PF_CHIN},
	{"Core ch *", PF_CHFX}, {"RECOLTE T*", PF_TRACKS}, {"Core bus *", PF_BUSES}};
constexpr Vocab kTapVocab{kTapWords, static_cast<int>(sizeof(kTapWords) / sizeof(kTapWords[0])), kTapFamilies, PF_COUNT, false};

// --- (lot 2412 moteurs 3) the models of MACRO B ----------------------------------------------------
enum ModelFamily : uint8_t { MF_DIGITAL, MF_FILTER, MF_PHYSICAL, MF_NOISE, MF_COUNT };
constexpr const char* kModelFamilies[MF_COUNT] = {"DIGITAL", "FILTER", "PHYSICAL", "NOISE"};
constexpr Word kModelWords[] = {
	{"CSAW", MF_DIGITAL}, {"BUZZ", MF_DIGITAL}, {"RING X3", MF_DIGITAL}, {"TOY", MF_DIGITAL}, {"QPSK", MF_DIGITAL}, {"CHAOS FM", MF_DIGITAL},
	{"COMB", MF_FILTER}, {"Z LOW", MF_FILTER}, {"Z BAND", MF_FILTER}, {"Z PEAK", MF_FILTER}, {"Z HIGH", MF_FILTER}, {"VOWEL", MF_FILTER},
	{"BOWED", MF_PHYSICAL}, {"BLOWN", MF_PHYSICAL}, {"FLUTED", MF_PHYSICAL}, {"BELL", MF_PHYSICAL},
	{"TWIN PK", MF_NOISE}, {"CLK NOIS", MF_NOISE}, {"MORSE", MF_NOISE}};
constexpr Vocab kModelVocab{kModelWords, static_cast<int>(sizeof(kModelWords) / sizeof(kModelWords[0])), kModelFamilies, MF_COUNT, false};

// --- a list "A|B|C" of a page, whatever the machine --------------------------------------------
/// How many names in "A|B|C".
constexpr int countOf(const char* steps) {
	int n = 0;
	for (const char* s = steps; s && *s; s = nextWord(s))
		n++;
	return n;
}
/// The vocabulary that knows the list, nullptr = none (or a short list).
inline const Vocab* vocabOf(const char* steps) {
	if (!steps || !*steps || countOf(steps) <= kLongList)
		return nullptr;
	return covers(kFilterVocab, steps) ? &kFilterVocab : covers(kStyleVocab, steps) ? &kStyleVocab : covers(kTableVocab, steps) ? &kTableVocab
	     : covers(kTapVocab, steps) ? &kTapVocab : covers(kModelVocab, steps) ? &kModelVocab : nullptr;
}
/// Position `i` of the list `steps`, turned. False: a list without families (the
/// caller's own law, one position a turn event).
inline bool stepsTurn(const char* steps, int& i, int delta, bool family) {
	const Vocab* v = vocabOf(steps);
	Named n;
	if (!v || !n.takeSteps(*v, steps) || !n.list.valid(i))
		return false;
	i = turn(n.list, i, delta, family);
	return true;
}
/// The family of position `i` of the list `steps`, nullptr = none: line 1 of its column.
inline const char* stepsFamily(const char* steps, int i) {
	const Vocab* v = vocabOf(steps);
	if (!v || i < 0)
		return nullptr;
	const char* s = steps;
	for (int k = 0; k < i && s; k++)
		s = nextWord(s);
	if (!s || !*s || sameWord(s, "OFF"))  // OFF is no family: the column keeps its name
		return nullptr;
	const int f = familyOfWord(*v, s);
	return f >= 0 ? v->names[f] : v->own && i == 0 ? v->names[0] : nullptr;
}
/// The name over the value: the family of a long list, else the setting's own name.
inline const char* columnName(const char* steps, float at, const char* own) {
	const char* fam = steps && at >= 0.f && at < static_cast<float>(kMax) ? stepsFamily(steps, static_cast<int>(at + 0.5f)) : nullptr;
	return fam ? fam : own;
}
/// A switch turned: by families when it is a long list, else one position; kept in lo..hi.
inline float stepsValue(const char* steps, float lo, float hi, float v, int delta, bool family) {
	int i = static_cast<int>(v - lo + 0.5f);
	if (delta != 0 && !stepsTurn(steps, i, delta, family))
		i += delta > 0 ? 1 : -1;
	const float to = lo + static_cast<float>(i);
	return to < lo ? lo : (to > hi ? hi : to);
}
/// The same for a list whose names are an array (`name(i)`) : -1 = unknown to the vocabulary.
template <class NameAt, class Ok = All>
int namedTurn(const Vocab& v, int count, NameAt name, int i, int delta, bool family, Ok ok = Ok()) {
	Named n;
	if (!n.take(v, count, name) || !n.list.valid(i)) {
		const int to = i + (delta > 0 ? 1 : delta < 0 ? -1 : 0);
		return to < 0 ? 0 : (to >= count ? count - 1 : to);
	}
	return turn(n.list, i, delta, family, ok);
}
/// A style of GEN by its name: its family ("STYLE" = unknown).
inline const char* styleFamily(const char* name) {
	const int f = name ? familyOfWord(kStyleVocab, name) : -1;
	return f < 0 ? "STYLE" : kStyleFamilies[f];
}
/// The styles of a machine, in the order of its enum.
template <int N>
int styleTurn(const char* const (&names)[N], int i, int delta, bool family) {
	return namedTurn(kStyleVocab, N, [&](int k) { return names[k]; }, i, delta, family);
}
/// The same, the family's choices in an order of the machine's own (its pads): order[k] = a style.
template <int N>
int styleTurn(const char* const (&names)[N], const int (&order)[N], int i, int delta, bool family) {
	int at = 0;
	for (int k = 0; k < N; k++)
		if (order[k] == i)
			at = k;
	return order[namedTurn(kStyleVocab, N, [&](int k) { return names[order[k]]; }, at, delta, family)];
}

}  // namespace families
}  // namespace core
