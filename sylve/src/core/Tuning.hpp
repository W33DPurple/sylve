#pragma once
// (2026-11-17, SONS3 jeu) MICRO-TONALITY: tunings beside Core's key. Pure
// C++17, no Rack dependency (tests/test_jeu.cpp).
//
// A tuning says where each of the twelve keys of the octave sounds, in cents
// above the ROOT of Core's key (the maqam, the raga, the gamelan scale start
// there), and how wide the octave is (1200 cents but for a Scala file that
// says otherwise). The machines keep thinking in semitones and in Core's
// moods (theory::mood): a note of the mood is a key, the tuning says its
// pitch. So a mood picks the notes, the tuning their exact place: RAST over
// the mood Bright plays C D E-half-flat F G A B-half-flat; BAYATI over Sad
// plays D E-half-flat F G A Bb C. Each tuning names the mood it fits
// (Table::mood: Shift + the encoder takes it too).
//
// The built-in tunings (kBuiltins, their text keys are saved in the patch):
//   EQUAL    12-TET (the default: nothing moves, to the bit)
//   JUST     JUST (5-limit), PYTHAG (3-limit), PARTIALS (the harmonic series
//            16..30 over the root: BRUME's partials, as twelve keys)
//   EDO      19-EDO and 31-EDO (the meantone keys: the twelve notes of the
//            chain of fifths), 24-EDO (quarter tones: the thirds, sixths and
//            sevenths neutral, the second of the maqams)
//   MAQAM    RAST, BAYATI, SABA, SIKAH, HIJAZ (Arabic, 24-EDO)
//   MAKAM    RAST TR, USSAK, HICAZ TR (Turkish, the 53 commas of Arel-Ezgi-Uzdilek)
//   RAGA     BILAWAL, YAMAN, KAFI, BHAIRAV, BHAIRAVI, TODI (the 22 shrutis,
//            the ratios of the thaat's notes; the other keys in 5-limit)
//   GAMELAN  SLENDRO (on the five notes of Floating), PELOG (on the white keys)
//   SCALA    the .scl files of Documents\PushRack\Scales, read on the UI
//            thread (SclLibrary::scan), never by the audio thread.
//
// A Scala file of twelve notes over an octave gives its twelve keys as they
// are. Another size gives, for each key, the degree nearest to it (a
// five-note file plays its five notes on the twelve keys, a 19 or 31-note one
// twelve of its notes): Push keys stay keys. The octave of the file (its last
// line) is kept: a stretched octave stays stretched.
//
// The audio thread reads only Live (atomics, published by the primary Push
// Core when the tuning changes): Live::semis(s, root) is a few loads, an
// interpolation between the two keys around a pitch that is not a whole
// semitone (a glide, a bend, a vibrato: the curve stays continuous). Not
// active (12-TET, no Core): the pitch is returned untouched.
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>  // (FIX2) std::atoi, std::atof: it compiled only after another header
#include <cstring>

namespace core {
namespace tuning {

constexpr int kKeys = 12;
constexpr int kNameLen = 12;   // shown on the Push (a column: 8 characters)
constexpr int kKeyLen = 64;    // the patch's text key ("rast", "scl:my file.scl")

enum Family : uint8_t { F_EQUAL, F_JUST, F_EDO, F_MAQAM, F_MAKAM, F_RAGA, F_GAMELAN, F_SCALA, F_COUNT };
inline const char* familyName(int f) {
	static const char* const kNames[] = {"EQUAL", "JUST", "EDO", "MAQAM", "MAKAM", "RAGA", "GAMELAN", "SCALA"};
	static_assert(sizeof(kNames) / sizeof(kNames[0]) == F_COUNT, "kNames: one entry per family (lot 0812D)");
	return kNames[f < 0 || f >= F_COUNT ? 0 : f];
}

/// A tuning on the twelve keys.
struct Table {
	const char* key;        // saved in the patch
	const char* name;       // shown (<= 8 characters)
	uint8_t family;
	int8_t mood;            // theory::mood() it fits, -1 = any
	float cents[kKeys];     // key k above the root, cents (cents[0] = 0)
	float period;           // the octave, cents
	const char* about;      // one line for the menus
};

constexpr int kBuiltins = 23;
inline const Table& builtin(int i) {
	// Cents worked out once (ratios: 1200 log2 r; 53 commas: 1200 / 53 each).
	static const Table kTables[kBuiltins] = {
		{"equal", "12-TET", F_EQUAL, -1, {0.f, 100.f, 200.f, 300.f, 400.f, 500.f, 600.f, 700.f, 800.f, 900.f, 1000.f, 1100.f}, 1200.f,
		 "equal temperament: nothing moves"},
		{"just5", "JUST", F_JUST, -1, {0.f, 111.73f, 203.91f, 315.64f, 386.31f, 498.04f, 590.22f, 701.96f, 813.69f, 884.36f, 1017.60f, 1088.27f}, 1200.f,
		 "5-limit just intonation (16/15 9/8 6/5 5/4 4/3 45/32 3/2 8/5 5/3 9/5 15/8)"},
		{"pythag", "PYTHAG", F_JUST, -1, {0.f, 90.22f, 203.91f, 294.13f, 407.82f, 498.04f, 611.73f, 701.96f, 792.18f, 905.87f, 996.09f, 1109.78f}, 1200.f,
		 "Pythagorean: pure fifths, bright thirds"},
		{"partials", "PARTIALS", F_JUST, -1, {0.f, 104.96f, 203.91f, 297.51f, 386.31f, 470.78f, 551.32f, 701.96f, 840.53f, 905.87f, 968.83f, 1088.27f}, 1200.f,
		 "harmonic series 16..30 over the root (BRUME's partials): 7th, 11th, 13th"},
		{"edo19", "19-EDO", F_EDO, -1, {0.f, 63.16f, 189.47f, 315.79f, 378.95f, 505.26f, 568.42f, 694.74f, 757.89f, 884.21f, 1010.53f, 1073.68f}, 1200.f,
		 "19 equal steps: the meantone keys (sweet thirds, narrow fifths)"},
		{"edo24", "24-EDO", F_EDO, -1, {0.f, 150.f, 200.f, 350.f, 350.f, 500.f, 600.f, 700.f, 800.f, 850.f, 1050.f, 1050.f}, 1200.f,
		 "quarter tones: neutral 2nd, 3rds, 6ths and 7ths"},
		{"edo31", "31-EDO", F_EDO, -1, {0.f, 77.42f, 193.55f, 309.68f, 387.10f, 503.23f, 580.65f, 696.77f, 774.19f, 890.32f, 1006.45f, 1083.87f}, 1200.f,
		 "31 equal steps: the meantone keys (near-pure thirds)"},
		{"rast", "RAST", F_MAQAM, 0, {0.f, 100.f, 200.f, 300.f, 350.f, 500.f, 600.f, 700.f, 800.f, 900.f, 1000.f, 1050.f}, 1200.f,
		 "maqam Rast: 3rd and 7th half-flat (fits Bright)"},
		{"bayati", "BAYATI", F_MAQAM, 4, {0.f, 100.f, 150.f, 300.f, 400.f, 500.f, 600.f, 700.f, 800.f, 900.f, 1000.f, 1100.f}, 1200.f,
		 "maqam Bayati: 2nd half-flat (fits Sad)"},
		{"saba", "SABA", F_MAQAM, 4, {0.f, 100.f, 150.f, 300.f, 400.f, 400.f, 600.f, 700.f, 800.f, 900.f, 1000.f, 1100.f}, 1200.f,
		 "maqam Saba: 2nd half-flat, diminished 4th (fits Sad)"},
		{"sikah", "SIKAH", F_MAQAM, 0, {0.f, 100.f, 150.f, 300.f, 350.f, 550.f, 600.f, 700.f, 800.f, 850.f, 1000.f, 1050.f}, 1200.f,
		 "maqam Sikah, from its half-flat tonic (fits Bright)"},
		{"hijaz", "HIJAZ", F_MAQAM, 5, {0.f, 100.f, 200.f, 400.f, 400.f, 500.f, 600.f, 700.f, 850.f, 900.f, 1000.f, 1100.f}, 1200.f,
		 "maqam Hijaz: augmented 2nd, 6th half-flat (fits Dark)"},
		{"rast_tr", "RAST TR", F_MAKAM, 0, {0.f, 100.f, 203.77f, 300.f, 384.91f, 498.11f, 600.f, 701.89f, 800.f, 905.66f, 1000.f, 1086.79f}, 1200.f,
		 "makam Rast (53 commas: 9 8 5 9 9 8 5; fits Bright)"},
		{"ussak", "USSAK", F_MAKAM, 4, {0.f, 100.f, 181.13f, 294.34f, 400.f, 498.11f, 600.f, 701.89f, 792.45f, 900.f, 996.23f, 1100.f}, 1200.f,
		 "makam Ussak (53 commas: 8 5 9 9 4 9 9; fits Sad)"},
		{"hicaz_tr", "HICAZ TR", F_MAKAM, 5, {0.f, 113.21f, 200.f, 384.91f, 400.f, 498.11f, 600.f, 701.89f, 792.45f, 900.f, 996.23f, 1100.f}, 1200.f,
		 "makam Hicaz (53 commas: 5 12 5 9 4 9 9; fits Dark)"},
		{"bilawal", "BILAWAL", F_RAGA, 0, {0.f, 111.73f, 203.91f, 315.64f, 386.31f, 498.04f, 590.22f, 701.96f, 813.69f, 905.87f, 1017.60f, 1088.27f}, 1200.f,
		 "thaat Bilawal in shrutis (9/8 5/4 4/3 3/2 27/16 15/8; fits Bright)"},
		{"yaman", "YAMAN", F_RAGA, 2, {0.f, 111.73f, 203.91f, 315.64f, 386.31f, 498.04f, 590.22f, 701.96f, 813.69f, 905.87f, 1017.60f, 1088.27f}, 1200.f,
		 "Yaman (Kalyan) in shrutis: tivra Ma 45/32 (fits Dreamy)"},
		{"kafi", "KAFI", F_RAGA, 7, {0.f, 111.73f, 203.91f, 315.64f, 386.31f, 498.04f, 590.22f, 701.96f, 813.69f, 884.36f, 996.09f, 1088.27f}, 1200.f,
		 "thaat Kafi in shrutis: komal Ga 6/5, komal Ni 16/9 (fits Old)"},
		{"bhairav", "BHAIRAV", F_RAGA, 6, {0.f, 111.73f, 111.73f, 386.31f, 386.31f, 498.04f, 590.22f, 701.96f, 813.69f, 884.36f, 1017.60f, 1088.27f}, 1200.f,
		 "Bhairav in shrutis: komal Re 16/15, Ga 5/4, komal Dha 8/5 (fits Tense)"},
		{"bhairavi", "BHAIRAVI", F_RAGA, 5, {0.f, 90.22f, 203.91f, 294.13f, 386.31f, 498.04f, 590.22f, 701.96f, 792.18f, 884.36f, 996.09f, 1088.27f}, 1200.f,
		 "Bhairavi in shrutis: the low komal notes 256/243 32/27 128/81 16/9 (fits Dark)"},
		{"todi", "TODI", F_RAGA, 5, {0.f, 90.22f, 203.91f, 294.13f, 386.31f, 590.22f, 590.22f, 701.96f, 792.18f, 884.36f, 1088.27f, 1088.27f}, 1200.f,
		 "Todi in shrutis: komal Re Ga Dha, tivra Ma, Ni (fits Dark)"},
		{"slendro", "SLENDRO", F_GAMELAN, 3, {0.f, 115.f, 231.f, 352.f, 474.f, 555.f, 636.f, 717.f, 836.f, 955.f, 1037.f, 1118.f}, 1200.f,
		 "gamelan slendro on the five notes of Floating (0 231 474 717 955)"},
		{"pelog", "PELOG", F_GAMELAN, 0, {0.f, 60.f, 120.f, 195.f, 270.f, 540.f, 605.f, 670.f, 727.f, 785.f, 867.f, 950.f}, 1200.f,
		 "gamelan pelog on the white keys (0 120 270 540 670 785 950)"},
	};
	return kTables[i < 0 || i >= kBuiltins ? 0 : i];
}

// ---------------------------------------------------------------------------------------
// Scala files
// ---------------------------------------------------------------------------------------

constexpr int kMaxScl = 64;        // files kept (the first 64 in name order)
constexpr int kMaxSclNotes = 256;  // degrees read from a file

/// A Scala file on the twelve keys.
struct SclEntry {
	char key[kKeyLen] = {};     // "scl:<file name>"
	char name[kNameLen] = {};   // the file name, cut
	char file[kKeyLen] = {};    // the file name
	float cents[kKeys] = {};
	float period = 1200.f;
	int notes = 0;              // the degrees of the file
};

/// The parse of a Scala text. False: not a scale. `cents` gets `notes`
/// values (degree 1 .. notes; the last is the period).
inline bool parseScl(const char* text, float* cents, int& notes, char* desc, size_t descSize) {
	notes = 0;
	if (desc && descSize)
		desc[0] = 0;
	int want = -1, line = 0;
	const char* p = text;
	while (p && *p) {
		const char* end = std::strchr(p, '\n');
		size_t len = end ? static_cast<size_t>(end - p) : std::strlen(p);
		char buf[160];
		size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
		std::memcpy(buf, p, n);
		buf[n] = 0;
		p = end ? end + 1 : nullptr;
		// Trim the end (\r, spaces).
		while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == ' ' || buf[n - 1] == '\t'))
			buf[--n] = 0;
		if (buf[0] == '!')
			continue;
		if (line == 0) {  // the description (may be empty)
			if (desc && descSize)
				std::snprintf(desc, descSize, "%s", buf);
			line++;
			continue;
		}
		const char* s = buf;
		while (*s == ' ' || *s == '\t')
			s++;
		if (line == 1) {
			if (!*s)
				continue;
			want = std::atoi(s);
			if (want <= 0 || want > kMaxSclNotes)
				return false;
			line++;
			continue;
		}
		if (!*s)
			continue;
		if (notes >= want)
			break;
		// A pitch: cents if there is a dot, else a ratio a/b or a whole number.
		const char* tok = s;
		bool dot = false, slash = false;
		for (const char* q = tok; *q && *q != ' ' && *q != '\t'; q++) {
			if (*q == '.')
				dot = true;
			if (*q == '/')
				slash = true;
		}
		float c;
		if (dot)
			c = static_cast<float>(std::atof(tok));
		else {
			double a = std::atof(tok), b = 1.0;
			if (slash)
				b = std::atof(std::strchr(tok, '/') + 1);
			if (!(a > 0.0) || !(b > 0.0))
				return false;
			c = static_cast<float>(1200.0 * std::log2(a / b));
		}
		if (!std::isfinite(c))
			return false;
		cents[notes++] = c;
	}
	return want > 0 && notes == want;
}

/// Degrees of a file (`notes` values, the last = the period) onto twelve keys:
/// twelve degrees over an octave as they are, else the degree nearest each key.
inline void sclToKeys(const float* degrees, int notes, float* keys, float& period) {
	period = notes > 0 && degrees[notes - 1] > 1.f ? degrees[notes - 1] : 1200.f;
	keys[0] = 0.f;
	if (notes == kKeys) {
		for (int k = 1; k < kKeys; k++)
			keys[k] = degrees[k - 1];
		return;
	}
	for (int k = 1; k < kKeys; k++) {
		float target = period * static_cast<float>(k) / kKeys;
		float best = 0.f, bestD = 1e9f;
		for (int d = -1; d < notes - 1; d++) {  // -1 = the root
			float v = d < 0 ? 0.f : degrees[d];
			float dd = std::fabs(v - target);
			if (dd < bestD) {
				bestD = dd;
				best = v;
			}
		}
		// The period itself is the next root: a key nearer to it than to any
		// degree takes the last degree below it (the keys never go back).
		keys[k] = best < keys[k - 1] ? keys[k - 1] : best;
	}
}

/// The Scala files read (UI thread writes, any thread reads). Entries are
/// only ever added: one that is published (index < count) never changes.
struct SclLibrary {
	SclEntry entry[kMaxScl];
	std::atomic<int> count{0};
	char folder[512] = {};      // where it read last (UI)
	int lastFound = 0;          // files seen at the last scan (UI)
	int lastBad = 0;            // files that were not scales (UI)

	int size() const { return count.load(std::memory_order_acquire); }
	int find(const char* key) const {
		int n = size();
		for (int i = 0; i < n; i++)
			if (std::strcmp(entry[i].key, key) == 0)
				return i;
		return -1;
	}
	/// UI thread: a file's text added under its name. -1 = not a scale or full.
	int add(const char* fileName, const char* text) {
		char key[kKeyLen];
		std::snprintf(key, sizeof(key), "scl:%s", fileName);
		int had = find(key);
		if (had >= 0)
			return had;
		int n = count.load(std::memory_order_relaxed);
		if (n >= kMaxScl)
			return -1;
		static float degrees[kMaxSclNotes];  // UI thread only
		int notes = 0;
		char desc[96];
		if (!parseScl(text, degrees, notes, desc, sizeof(desc)))
			return -1;
		SclEntry& e = entry[n];
		std::snprintf(e.key, sizeof(e.key), "%s", key);
		std::snprintf(e.file, sizeof(e.file), "%s", fileName);
		// The name: the file's name without ".scl", upper case, cut.
		char nm[kNameLen];
		size_t j = 0;
		for (const char* q = fileName; *q && j + 1 < sizeof(nm); q++) {
			if (*q == '.' && std::strcmp(q, ".scl") == 0)
				break;
			char ch = *q;
			nm[j++] = (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 32) : ch;
		}
		nm[j] = 0;
		std::snprintf(e.name, sizeof(e.name), "%.8s", nm);
		e.notes = notes;
		sclToKeys(degrees, notes, e.cents, e.period);
		count.store(n + 1, std::memory_order_release);
		return n;
	}
};
inline SclLibrary g_scl;  // one for the plugin
inline SclLibrary& scl() { return g_scl; }

// ---------------------------------------------------------------------------------------
// The list Core walks: the built-ins, then the Scala files
// ---------------------------------------------------------------------------------------

inline int total() { return kBuiltins + scl().size(); }
inline const char* nameOf(int i) {
	if (i < kBuiltins)
		return builtin(i).name;
	int s = i - kBuiltins;
	return s < scl().size() ? scl().entry[s].name : "?";
}
inline const char* keyOf(int i) {
	if (i < kBuiltins)
		return builtin(i).key;
	int s = i - kBuiltins;
	return s < scl().size() ? scl().entry[s].key : "equal";
}
inline int familyOf(int i) { return i < kBuiltins ? static_cast<int>(builtin(i).family) : static_cast<int>(F_SCALA); }
inline int moodOf(int i) { return i < kBuiltins ? builtin(i).mood : -1; }
inline void centsOf(int i, float* cents, float& period) {
	if (i < kBuiltins) {
		for (int k = 0; k < kKeys; k++)
			cents[k] = builtin(i).cents[k];
		period = builtin(i).period;
		return;
	}
	int s = i - kBuiltins;
	if (s >= scl().size()) {
		centsOf(0, cents, period);
		return;
	}
	for (int k = 0; k < kKeys; k++)
		cents[k] = scl().entry[s].cents[k];
	period = scl().entry[s].period;
}
/// The index of a saved key, -1 = unknown (a Scala file that is not there).
inline int indexOf(const char* key) {
	if (!key)
		return -1;
	for (int i = 0; i < kBuiltins; i++)
		if (std::strcmp(builtin(i).key, key) == 0)
			return i;
	int s = scl().find(key);
	return s >= 0 ? kBuiltins + s : -1;
}
/// The next tuning of family `f` after `from` (round), -1 = none.
inline int nextInFamily(int f, int from) {
	int n = total();
	for (int k = 1; k <= n; k++) {
		int i = ((from < 0 ? -1 : from) + k) % n;
		if (familyOf(i) == f)
			return i;
	}
	return -1;
}

// ---------------------------------------------------------------------------------------
// What plays: published by the primary Push Core, read by the machines
// ---------------------------------------------------------------------------------------

struct Live {
	std::atomic<bool> active{false};
	std::atomic<int> index{0};
	std::atomic<uint32_t> generation{0};
	std::atomic<float> period{1200.f};
	// Constant-initialized (no guard, no lock on the first call from the audio thread).
	std::atomic<float> cents[kKeys] = {{0.f}, {100.f}, {200.f}, {300.f}, {400.f}, {500.f},
	                                   {600.f}, {700.f}, {800.f}, {900.f}, {1000.f}, {1100.f}};
	/// Core: tuning `i` plays from now on.
	void publish(int i) {
		float c[kKeys], p = 1200.f;
		centsOf(i, c, p);
		bool eq = p == 1200.f;
		for (int k = 0; k < kKeys; k++) {
			cents[k].store(c[k], std::memory_order_relaxed);
			if (c[k] != 100.f * k)
				eq = false;
		}
		period.store(p, std::memory_order_relaxed);
		index.store(i, std::memory_order_relaxed);
		generation.fetch_add(1, std::memory_order_relaxed);
		active.store(!eq, std::memory_order_release);
	}
	bool on() const { return active.load(std::memory_order_acquire); }
	/// The pitch of key `k` (semitones above the root, any integer), semitones.
	float keySemis(int k) const {
		int oct = k >= 0 ? k / kKeys : -((-k + kKeys - 1) / kKeys);
		int i = k - oct * kKeys;
		return (static_cast<float>(oct) * period.load(std::memory_order_relaxed) + cents[i].load(std::memory_order_relaxed)) / 100.f;
	}
	/// Semitones from C4 (a note of the machines, any real number), tuned
	/// over `root` (0 = C .. 11). Untouched while 12-TET plays.
	float semis(float s, int root) const {
		if (!on())
			return s;
		float rel = s - static_cast<float>(root);
		float fl = std::floor(rel);
		int k = static_cast<int>(fl);
		float f = rel - fl;
		float a = keySemis(k);
		if (f <= 0.f)
			return static_cast<float>(root) + a;
		float b = keySemis(k + 1);
		return static_cast<float>(root) + a + f * (b - a);
	}
	/// The same in volts (1 V/oct, 0 V = C4).
	float volts(float v, int root) const { return on() ? semis(v * 12.f, root) / 12.f : v; }
	/// The same for a frequency (Hz) of an equal-tempered note.
	float hz(float f, int root, float c4Hz = 261.6256f) const {
		if (!on() || !(f > 0.f))
			return f;
		float s = 12.f * std::log2(f / c4Hz);
		return c4Hz * std::exp2(semis(s, root) / 12.f);
	}
	/// Cents key `pc` (0..11 above the root) lies from 12-TET.
	float deviation(int pc) const {
		pc = ((pc % kKeys) + kKeys) % kKeys;
		return cents[pc].load(std::memory_order_relaxed) - 100.f * pc;
	}
};
inline Live g_live;  // one for the plugin
inline Live& live() { return g_live; }

/// Shorthands for the machines.
inline float semis(float s, int root) { return live().semis(s, root); }
inline float volts(float v, int root) { return live().volts(v, root); }
inline float hz(float f, int root) { return live().hz(f, root); }
inline bool on() { return live().on(); }

}  // namespace tuning
}  // namespace core
