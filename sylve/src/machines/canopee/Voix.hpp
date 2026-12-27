#pragma once
// (v3 SOURCE, 2026-11-23) The talking voice of the house: a small formant
// speech synthesizer in the manner of the Speak & Spell (TI, 1978) and of the
// Votrax / SP0256 phoneme chips of the rave records. Pure C++17, no Rack
// header, nothing allocated after the dictionary is built (once, static).
//
// THE PLAN (Klatt's cascade, much reduced [D. Klatt, "Software for a
// cascade/parallel formant synthesizer", JASA 67, 1980]): a voiced source (a
// band-limited saw, tilted down: the glottis) and noise (the breath) go
// through three resonators in a row on the formants F1 F2 F3 and a fixed
// fourth; the fricatives (S, SH, F, the bursts of the stops) are noise through
// a band pass of their own, added. Each phoneme is a target (F1 F2 F3, the
// voicing, the breath, the frication and its band) held for its time; the
// formants glide from one target to the next (18 ms), the levels faster (5
// ms): the coarticulation of a cheap chip, which is the sound we want.
//
// THE WORDS. A dictionary of short words spelled in ARPAbet (the digits, the
// rave and tekno words, a few letters spelled, a few robot words) and phrases
// of words (kPhrases). The formants are the averages of Peterson & Barney
// (1952) for a male voice; the consonants' targets are Klatt's loci, rounded.
// (est.): every duration, the stops' bursts, the noise bands, the tilt.
//
// What the Speak & Spell adds is not here (its LPC-10 chip, its ROM): what is
// here sounds like it because of what SPEAK does around it (the 8 kHz and the
// few bits of CRUSH, the falling inflection, the monotone of ROBOT).
#include <cmath>
#include <cstdint>
#include <cstring>

namespace voix {

constexpr float kPi = 3.14159265f;

enum Kind : uint8_t { K_VOWEL, K_DIPH, K_APPROX, K_NASAL, K_FRIC, K_VFRIC, K_STOP, K_VSTOP, K_ASPIR, K_PAUSE, K_AFFR, K_VAFFR };

struct Phoneme {
	const char* name;
	uint8_t kind;
	float f1, f2, f3;
	float g1, g2, g3;  // a diphthong's second target (0: none)
	float ff, fbw;     // the frication's band (Hz)
	float amp;         // the frication's level, or the voicing of an approximant / nasal
	uint16_t ms;
};

// clang-format off
constexpr Phoneme kPhonemes[] = {
	{"_",  K_PAUSE,  500, 1500, 2500, 0, 0, 0, 0, 0, 0, 70},
	{"IY", K_VOWEL,  270, 2290, 3010, 0, 0, 0, 0, 0, 1, 130},
	{"IH", K_VOWEL,  390, 1990, 2550, 0, 0, 0, 0, 0, 1, 100},
	{"EH", K_VOWEL,  530, 1840, 2480, 0, 0, 0, 0, 0, 1, 110},
	{"AE", K_VOWEL,  660, 1720, 2410, 0, 0, 0, 0, 0, 1, 140},
	{"AA", K_VOWEL,  730, 1090, 2440, 0, 0, 0, 0, 0, 1, 150},
	{"AO", K_VOWEL,  570,  840, 2410, 0, 0, 0, 0, 0, 1, 150},
	{"UH", K_VOWEL,  440, 1020, 2240, 0, 0, 0, 0, 0, 1, 100},
	{"UW", K_VOWEL,  300,  870, 2240, 0, 0, 0, 0, 0, 1, 140},
	{"AH", K_VOWEL,  640, 1190, 2390, 0, 0, 0, 0, 0, 1, 100},
	{"ER", K_VOWEL,  490, 1350, 1690, 0, 0, 0, 0, 0, 1, 140},
	{"EY", K_DIPH,   530, 1840, 2480, 270, 2290, 3010, 0, 0, 1, 170},
	{"AY", K_DIPH,   730, 1090, 2440, 300, 2200, 2950, 0, 0, 1, 200},
	{"OW", K_DIPH,   570,  840, 2410, 320,  880, 2250, 0, 0, 1, 180},
	{"AW", K_DIPH,   730, 1090, 2440, 320,  880, 2250, 0, 0, 1, 200},
	{"OY", K_DIPH,   570,  840, 2410, 280, 2250, 2950, 0, 0, 1, 200},
	{"L",  K_APPROX, 360, 1300, 2700, 0, 0, 0, 0, 0, 0.75f, 70},
	{"R",  K_APPROX, 420, 1250, 1600, 0, 0, 0, 0, 0, 0.75f, 70},
	{"W",  K_APPROX, 300,  610, 2200, 0, 0, 0, 0, 0, 0.6f, 60},
	{"Y",  K_APPROX, 260, 2070, 3020, 0, 0, 0, 0, 0, 0.6f, 60},
	{"M",  K_NASAL,  260, 1000, 2200, 0, 0, 0, 0, 0, 0.5f, 80},
	{"N",  K_NASAL,  260, 1500, 2500, 0, 0, 0, 0, 0, 0.5f, 75},
	{"NG", K_NASAL,  260, 2000, 2700, 0, 0, 0, 0, 0, 0.5f, 80},
	{"F",  K_FRIC,   400, 1100, 2400, 0, 0, 0, 6000, 4000, 0.45f, 110},
	{"TH", K_FRIC,   400, 1400, 2500, 0, 0, 0, 5000, 4500, 0.3f, 100},
	{"S",  K_FRIC,   400, 1700, 2600, 0, 0, 0, 6800, 2200, 0.85f, 120},
	{"SH", K_FRIC,   400, 1800, 2400, 0, 0, 0, 2900, 1600, 0.85f, 120},
	{"V",  K_VFRIC,  280, 1100, 2400, 0, 0, 0, 5000, 4000, 0.3f, 70},
	{"DH", K_VFRIC,  280, 1400, 2500, 0, 0, 0, 4500, 4500, 0.2f, 55},
	{"Z",  K_VFRIC,  280, 1700, 2600, 0, 0, 0, 6500, 2200, 0.55f, 90},
	{"ZH", K_VFRIC,  280, 1800, 2400, 0, 0, 0, 2800, 1600, 0.55f, 90},
	{"HH", K_ASPIR,  500, 1500, 2500, 0, 0, 0, 0, 0, 0.7f, 70},
	{"P",  K_STOP,   400, 1000, 2200, 0, 0, 0, 1200, 2500, 0.6f, 60},
	{"T",  K_STOP,   400, 1700, 2600, 0, 0, 0, 4500, 3000, 0.8f, 60},
	{"K",  K_STOP,   400, 1900, 2500, 0, 0, 0, 2400, 1800, 0.8f, 65},
	{"B",  K_VSTOP,  200, 1100, 2150, 0, 0, 0, 1200, 2500, 0.4f, 55},
	{"D",  K_VSTOP,  200, 1600, 2600, 0, 0, 0, 4000, 3000, 0.45f, 50},
	{"G",  K_VSTOP,  200, 1990, 2850, 0, 0, 0, 2400, 1800, 0.45f, 55},
	{"CH", K_AFFR,   400, 1800, 2400, 0, 0, 0, 3000, 1800, 0.8f, 120},
	{"JH", K_VAFFR,  280, 1800, 2400, 0, 0, 0, 2800, 1700, 0.55f, 100},
};
// clang-format on
constexpr int kPhonemeCount = static_cast<int>(sizeof(kPhonemes) / sizeof(kPhonemes[0]));

inline int phonemeIndex(const char* s, int n) {
	for (int i = 0; i < kPhonemeCount; i++) {
		const char* p = kPhonemes[i].name;
		int k = static_cast<int>(std::strlen(p));
		if (k == n && std::strncmp(p, s, static_cast<size_t>(n)) == 0)
			return i;
	}
	return -1;
}

// --- the words -------------------------------------------------------------------------------
struct WordDef {
	const char* word;
	const char* arpa;
};
// clang-format off
constexpr WordDef kWords[] = {
	{"ZERO", "Z IY R OW"}, {"ONE", "W AH N"}, {"TWO", "T UW"}, {"THREE", "TH R IY"}, {"FOUR", "F AO R"},
	{"FIVE", "F AY V"}, {"SIX", "S IH K S"}, {"SEVEN", "S EH V AH N"}, {"EIGHT", "EY T"}, {"NINE", "N AY N"},
	{"TEN", "T EH N"},
	{"TEKNO", "T EH K N OW"}, {"FREE", "F R IY"}, {"PARTY", "P AA R T IY"}, {"SOUND", "S AW N D"},
	{"SYSTEM", "S IH S T AH M"}, {"HARD", "HH AA R D"}, {"BASS", "B EY S"}, {"TRIBE", "T R AY B"},
	{"ACID", "AE S IH D"}, {"DROP", "D R AA P"}, {"MACHINE", "M AH SH IY N"}, {"ROBOT", "R OW B AA T"},
	{"PSY", "S AY"}, {"TRANCE", "T R AE N S"}, {"SPACE", "S P EY S"}, {"MIND", "M AY N D"},
	{"ALIEN", "EY L IY AH N"}, {"CONTACT", "K AA N T AE K T"}, {"ENERGY", "EH N ER JH IY"}, {"HIGHER", "HH AY ER"},
	{"RAVE", "R EY V"}, {"JUMP", "JH AH M P"}, {"MOVE", "M UW V"}, {"DANCE", "D AE N S"},
	{"LOUDER", "L AW D ER"}, {"FASTER", "F AE S T ER"}, {"NOW", "N AW"}, {"GO", "G OW"},
	{"COMPUTER", "K AH M P Y UW T ER"}, {"WARNING", "W AO R N IH NG"}, {"ERROR", "EH R ER"}, {"ON", "AA N"},
	{"OFF", "AO F"}, {"HELLO", "HH EH L OW"}, {"YES", "Y EH S"}, {"NO", "N OW"},
	{"S", "EH S"}, {"P", "P IY"}, {"E", "IY"}, {"L", "EH L"}, {"SPELL", "S P EH L"}, {"SPEAK", "S P IY K"},
	{"FIRE", "F AY ER"}, {"WATER", "W AO T ER"}, {"EARTH", "ER TH"}, {"AIR", "EH R"},
	{"PEACE", "P IY S"}, {"LOVE", "L AH V"}, {"UNITY", "Y UW N IH T IY"}, {"RESPECT", "R IH S P EH K T"},
	{"BOOM", "B UW M"}, {"KICK", "K IH K"}, {"BEAT", "B IY T"}, {"POWER", "P AW ER"},
	{"AAH", "AA AA"}, {"OOH", "UW UW"}, {"EEH", "IY IY"}, {"OH", "OW"},
	{"TIME", "T AY M"}, {"UP", "AH P"}, {"DOWN", "D AW N"}, {"AGAIN", "AH G EH N"}, {"WORLD", "W ER L D"},
	{"NIGHT", "N AY T"}, {"DARK", "D AA R K"}, {"FOREST", "F AO R AH S T"}, {"SHAMAN", "SH AA M AH N"},
};
// clang-format on
constexpr int kWordCount = static_cast<int>(sizeof(kWords) / sizeof(kWords[0]));

inline int wordIndex(const char* w) {
	for (int i = 0; i < kWordCount; i++)
		if (std::strcmp(kWords[i].word, w) == 0)
			return i;
	return 0;
}

/// The phrases (PHRASE): words said one after the other, a word a note.
struct PhraseDef {
	const char* name;  // <= 8 characters
	const char* words;
};
// clang-format off
constexpr PhraseDef kPhrases[] = {
	{"DIGITS",   "ONE TWO THREE FOUR FIVE SIX SEVEN EIGHT"},
	{"COUNT",    "ONE TWO THREE FOUR"},
	{"TEKNO",    "TEKNO FREE PARTY SOUND SYSTEM TEKNO HARD BASS"},
	{"ACID",     "ACID ACID BASS DROP ACID MACHINE ACID NOW"},
	{"PSY",      "PSY TRANCE SPACE MIND ALIEN CONTACT ENERGY HIGHER"},
	{"RAVE",     "RAVE JUMP MOVE DANCE LOUDER FASTER HIGHER NOW"},
	{"ROBOT",    "ROBOT COMPUTER WARNING ERROR SYSTEM ON OFF HELLO"},
	{"SPELL",    "S P E L L SPELL SPEAK SPELL"},
	{"ELEMENTS", "FIRE WATER EARTH AIR FIRE WATER EARTH AIR"},
	{"PLUR",     "PEACE LOVE UNITY RESPECT"},
	{"BOOM",     "BOOM KICK BEAT DROP BOOM BOOM KICK POWER"},
	{"VOWELS",   "AAH OOH EEH OH"},
	{"TRIBE",    "TRIBE FREE PARTY TRIBE SOUND SYSTEM NIGHT FOREST"},
	{"DARK",     "DARK NIGHT FOREST SHAMAN MIND SPACE TIME DOWN"},
	{"UP",       "UP UP AGAIN HIGHER GO GO NOW WORLD"},
	{"YESNO",    "YES NO YES NO ON OFF ON OFF"},
};
// clang-format on
constexpr int kPhraseCount = static_cast<int>(sizeof(kPhrases) / sizeof(kPhrases[0]));
constexpr const char* kPhraseSteps = "DIGITS|COUNT|TEKNO|ACID|PSY|RAVE|ROBOT|SPELL|ELEMENTS|PLUR|BOOM|VOWELS|TRIBE|DARK|UP|YESNO";

constexpr int kMaxPhonemes = 12, kMaxWordsInPhrase = 8;
/// Every word as phoneme numbers, every phrase as word numbers: parsed once.
struct Dictionary {
	int8_t ph[kWordCount][kMaxPhonemes];
	int8_t phCount[kWordCount] = {};
	int8_t words[kPhraseCount][kMaxWordsInPhrase];
	int8_t wordCount[kPhraseCount] = {};
	Dictionary() {
		for (int w = 0; w < kWordCount; w++) {
			const char* s = kWords[w].arpa;
			int n = 0;
			while (*s && n < kMaxPhonemes) {
				while (*s == ' ')
					s++;
				const char* t = s;
				while (*t && *t != ' ')
					t++;
				int k = phonemeIndex(s, static_cast<int>(t - s));
				if (k >= 0)
					ph[w][n++] = static_cast<int8_t>(k);
				s = t;
			}
			phCount[w] = static_cast<int8_t>(n);
		}
		for (int p = 0; p < kPhraseCount; p++) {
			const char* s = kPhrases[p].words;
			int n = 0;
			char buf[16];
			while (*s && n < kMaxWordsInPhrase) {
				while (*s == ' ')
					s++;
				int k = 0;
				while (*s && *s != ' ' && k < 15)
					buf[k++] = *s++;
				buf[k] = 0;
				if (k > 0)
					words[p][n++] = static_cast<int8_t>(wordIndex(buf));
			}
			wordCount[p] = static_cast<int8_t>(n);
		}
	}
	static const Dictionary& get() {
		static const Dictionary d;
		return d;
	}
};

// --- the resonators ----------------------------------------------------------------------------
/// Klatt's resonator: y = A x + B y1 + C y2, unity gain at DC.
struct Reso {
	float a = 1.f, b = 0.f, c = 0.f, y1 = 0.f, y2 = 0.f;
	void set(float hz, float bw, float sr) {
		float t = 1.f / sr;
		hz = hz > 0.45f * sr ? 0.45f * sr : (hz < 40.f ? 40.f : hz);
		c = -std::exp(-2.f * kPi * bw * t);
		b = 2.f * std::exp(-kPi * bw * t) * std::cos(2.f * kPi * hz * t);
		a = 1.f - b - c;
	}
	float step(float x) {
		float y = a * x + b * y1 + c * y2;
		y2 = y1;
		y1 = y;
		return y;
	}
	void reset() { y1 = y2 = 0.f; }
};
/// A band pass of unit peak (TPT state variable) for the frication.
struct Band {
	float ic1 = 0.f, ic2 = 0.f, a1 = 1.f, a2 = 0.f, a3 = 0.f, k = 1.f;
	void set(float hz, float bw, float sr) {
		hz = hz > 0.45f * sr ? 0.45f * sr : (hz < 60.f ? 60.f : hz);
		float q = hz / (bw < 50.f ? 50.f : bw);
		float g = std::tan(kPi * hz / sr);
		k = 1.f / (q < 0.3f ? 0.3f : q);
		a1 = 1.f / (1.f + g * (g + k));
		a2 = g * a1;
		a3 = g * a2;
	}
	float step(float x) {
		float v3 = x - ic2;
		float v1 = a1 * ic1 + a2 * v3;
		float v2 = ic2 + a2 * ic1 + a3 * v3;
		ic1 = 2.f * v1 - ic1;
		ic2 = 2.f * v2 - ic2;
		return k * v1;
	}
	void reset() { ic1 = ic2 = 0.f; }
};

// --- a talker: one voice that says words ------------------------------------------------------
/// A segment of a word being said: the targets held for `len` samples.
struct Segment {
	float f[3];
	float av, ah, af;  // voicing, breath (aspiration), frication
	float ff, fbw;
	float len;         // samples
	bool glideFast;    // a burst: the levels jump
};

struct Talker {
	static constexpr int kMaxSegs = 40;
	Segment seg[kMaxSegs];
	int segCount = 0, segAt = 0;
	float segPos = 0.f;
	bool talking = false;
	// What is said now (smoothed).
	float f[3] = {500.f, 1500.f, 2500.f}, av = 0.f, ah = 0.f, af = 0.f, ff = 4000.f, fbw = 3000.f;
	Reso r1, r2, r3, r4;
	Band fric;
	float ph = 0.f, tilt = 0.f;
	uint32_t noise = 0x1234567u;
	float sr = 48000.f;
	int coefCount = 0;
	float kf = 0.f, ka = 0.f, kb = 0.f;
	float progress = 0.f;  // 0..1 over the word (the inflection)
	int word = -1;
	// What the caller sets.
	float pitchHz = 110.f;
	float rate = 1.f;      // the speed of speech (0.5 .. 2)
	float shift = 1.f;     // the formants multiplied (0.7 a giant .. 1.5 a child)
	float buzz = 0.5f;     // the glottis: 0 smooth .. 1 buzzing
	float whisper = 0.f;   // 1: no voicing, breath instead

	void setSampleRate(float rate_) {
		sr = rate_ > 1000.f ? rate_ : 48000.f;
		kf = 1.f - std::exp(-1.f / (0.018f * sr));
		ka = 1.f - std::exp(-1.f / (0.005f * sr));
		kb = 1.f - std::exp(-1.f / (0.0008f * sr));
		r4.set(3500.f, 250.f, sr);
		coefCount = 0;
	}
	float white() {
		noise ^= noise << 13;
		noise ^= noise >> 17;
		noise ^= noise << 5;
		return static_cast<float>(noise) * (2.f / 4294967295.f) - 1.f;
	}
	void silence() {
		talking = false;
		segCount = segAt = 0;
		av = ah = af = 0.f;
	}
	void reset() {
		silence();
		r1.reset();
		r2.reset();
		r3.reset();
		r4.reset();
		fric.reset();
	}
	/// The phoneme after `i` of the word that has formants (a vowel's, for HH and the bursts).
	static const Phoneme* nextVoiced(const int8_t* ph, int n, int i) {
		for (int k = i + 1; k < n; k++) {
			const Phoneme& p = kPhonemes[ph[k]];
			if (p.kind == K_VOWEL || p.kind == K_DIPH || p.kind == K_APPROX || p.kind == K_NASAL)
				return &p;
		}
		return nullptr;
	}
	void push(float f1, float f2, float f3, float av_, float ah_, float af_, float ff_, float fbw_, float ms, bool fast = false) {
		if (segCount >= kMaxSegs)
			return;
		if (av_ >= 0.5f)
			voicedTo = segCount;
		Segment& s = seg[segCount++];
		s.f[0] = f1;
		s.f[1] = f2;
		s.f[2] = f3;
		s.av = av_;
		s.ah = ah_;
		s.af = af_;
		s.ff = ff_;
		s.fbw = fbw_;
		s.len = ms * 0.001f * sr / (rate < 0.25f ? 0.25f : rate);
		s.glideFast = fast;
	}
	/// Says word `w` (kWords) from its start.
	void say(int w) {
		const Dictionary& d = Dictionary::get();
		if (w < 0 || w >= kWordCount)
			return;
		word = w;
		segCount = segAt = voicedTo = 0;
		segPos = 0.f;
		const int8_t* ph = d.ph[w];
		int n = d.phCount[w];
		for (int i = 0; i < n; i++) {
			const Phoneme& p = kPhonemes[ph[i]];
			const Phoneme* nv = nextVoiced(ph, n, i);
			float nf1 = nv ? nv->f1 : 500.f, nf2 = nv ? nv->f2 : 1500.f, nf3 = nv ? nv->f3 : 2500.f;
			switch (p.kind) {
				case K_VOWEL: push(p.f1, p.f2, p.f3, 1.f, 0.03f, 0.f, 4000.f, 3000.f, p.ms); break;
				case K_DIPH:
					push(p.f1, p.f2, p.f3, 1.f, 0.03f, 0.f, 4000.f, 3000.f, 0.55f * p.ms);
					push(p.g1, p.g2, p.g3, 1.f, 0.03f, 0.f, 4000.f, 3000.f, 0.45f * p.ms);
					break;
				case K_APPROX: push(p.f1, p.f2, p.f3, p.amp, 0.f, 0.f, 4000.f, 3000.f, p.ms); break;
				case K_NASAL: push(p.f1, p.f2, p.f3, p.amp, 0.f, 0.f, 4000.f, 3000.f, p.ms); break;
				case K_FRIC: push(nf1, nf2, nf3, 0.f, 0.f, p.amp, p.ff, p.fbw, p.ms); break;
				case K_VFRIC: push(p.f1, p.f2, p.f3, 0.45f, 0.f, p.amp, p.ff, p.fbw, p.ms); break;
				case K_ASPIR: push(nf1, nf2, nf3, 0.f, p.amp, 0.f, 4000.f, 3000.f, p.ms); break;
				case K_STOP:
					push(p.f1, p.f2, p.f3, 0.f, 0.f, 0.f, p.ff, p.fbw, p.ms);  // the closure
					push(p.f1, p.f2, p.f3, 0.f, 0.f, p.amp, p.ff, p.fbw, 12.f, true);  // the burst
					push(nf1, nf2, nf3, 0.f, 0.55f, 0.08f, p.ff, p.fbw, 35.f);  // the aspiration
					break;
				case K_VSTOP:
					push(p.f1, p.f2, p.f3, 0.12f, 0.f, 0.f, p.ff, p.fbw, p.ms);  // the voice bar
					push(p.f1, p.f2, p.f3, 0.4f, 0.f, p.amp, p.ff, p.fbw, 10.f, true);
					break;
				case K_AFFR:
					push(nf1, nf2, nf3, 0.f, 0.f, 0.f, p.ff, p.fbw, 45.f);
					push(nf1, nf2, nf3, 0.f, 0.f, p.amp, p.ff, p.fbw, p.ms, true);
					break;
				case K_VAFFR:
					push(p.f1, p.f2, p.f3, 0.12f, 0.f, 0.f, p.ff, p.fbw, 40.f);
					push(p.f1, p.f2, p.f3, 0.45f, 0.f, p.amp, p.ff, p.fbw, p.ms, true);
					break;
				default: push(f[0], f[1], f[2], 0.f, 0.f, 0.f, 4000.f, 3000.f, p.ms); break;
			}
		}
		push(f[0], f[1], f[2], 0.f, 0.f, 0.f, 4000.f, 3000.f, 25.f);  // the end: the voice stops
		talking = true;
		progress = 0.f;
	}
	/// Holds the word where it is (FREEZE): the segment playing lasts. (corr3) A
	/// consonant goes on to the next vowel first (its closure is a silence), and
	/// the silence of the end ends.
	bool frozen = false;
	int voicedTo = 0;  // the last voiced segment of the word
	bool holds() const { return frozen && segAt < segCount - 1 && (seg[segAt].av >= 0.5f || segAt > voicedTo); }
	/// One sample (about 0.4 RMS, peaks under 3).
	float next() {
		if (talking && !holds()) {
			segPos += 1.f;
			if (segPos >= seg[segAt].len) {
				segPos = 0.f;
				if (++segAt >= segCount) {
					talking = false;
					segAt = segCount - 1;
				}
			}
			progress = segCount > 0 ? static_cast<float>(segAt) / static_cast<float>(segCount) : 1.f;
		}
		const Segment* s = segCount > 0 ? &seg[segAt] : nullptr;
		float tav = talking && s ? s->av : 0.f, tah = talking && s ? s->ah : 0.f, taf = talking && s ? s->af : 0.f;
		if (s) {
			for (int i = 0; i < 3; i++)
				f[i] += kf * (s->f[i] - f[i]);
			ff += kf * (s->ff - ff);
			fbw += kf * (s->fbw - fbw);
		}
		float k = s && s->glideFast ? kb : ka;
		// The whisper: the voicing turned to breath.
		float w = whisper < 0.f ? 0.f : (whisper > 1.f ? 1.f : whisper);
		float tav2 = tav * (1.f - w);
		tah = tah + 1.8f * tav * w;
		av += k * (tav2 - av);
		ah += k * (tah - ah);
		af += k * (taf - af);
		if (--coefCount <= 0) {
			coefCount = 8;
			r1.set(f[0] * shift, 70.f, sr);
			r2.set(f[1] * shift, 100.f, sr);
			r3.set(f[2] * shift, 160.f, sr);
			fric.set(ff * (0.75f + 0.25f * shift), fbw, sr);
		}
		// The glottis: a band-limited saw, tilted down (BUZZ keeps more of its top).
		float inc = pitchHz / sr;
		inc = inc > 0.45f ? 0.45f : (inc < 0.f ? 0.f : inc);
		ph += inc;
		if (ph >= 1.f)
			ph -= 1.f;
		float saw = 2.f * ph - 1.f;
		if (ph < inc) {
			float t = ph / inc;
			saw -= t + t - t * t - 1.f;
		}
		else if (ph > 1.f - inc) {
			float t = (ph - 1.f) / inc;
			saw -= t * t + t + t + 1.f;
		}
		float b = buzz < 0.f ? 0.f : (buzz > 1.f ? 1.f : buzz);
		tilt += (0.12f + 0.5f * b) * (saw - tilt);
		float n = white();
		float x = av * (-tilt) * 1.6f + ah * n * 0.35f;
		if (av < 1e-4f && ah < 1e-4f && af < 1e-4f && !talking) {
			r1.y1 *= 0.99f;
			r2.y1 *= 0.99f;
		}
		float y = r4.step(r3.step(r2.step(r1.step(x))));
		float fr = af > 1e-4f ? af * fric.step(n) * 1.1f : 0.f;
		// About 0.4 RMS over the dictionary (1.3 before the trim; the resonances' peaks stay under 3).
		float out = 0.3f * (y + fr);
		return std::isfinite(out) ? out : (reset(), 0.f);
	}
	/// The inflection of the Speak & Spell: up a little at the start, falling to the end (semitones).
	float inflection() const { return 2.f - 5.f * progress; }
	bool busy() const { return talking; }
};

}  // namespace voix
