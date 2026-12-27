#pragma once
// (lot 2512, circuits) The words that SPELL (Lpc.hpp) and SAM (Sam.hpp) say: the
// dictionary of SOURCE (canopee/Voix.hpp, written for the house), and which word a
// note says. Nothing of Texas Instruments' or of Don't Ask Software's lists.
#include "../canopee/Voix.hpp"
#include "Outils.hpp"

namespace moteurs {
namespace paroles {

/// READ: SING, the next word, its last vowel held as long as the note; WORD, the
/// next word and no more; PHRASE, the words one after the other while the note is
/// held; RANDOM, any word of the dictionary, sung; LOOP, the first word, over and over.
enum Read { R_SING, R_WORD, R_PHRASE, R_RANDOM, R_LOOP, kReads };
constexpr const char* kReadSteps = "SING|WORD|PHRASE|RANDOM|LOOP";

struct Reader {
	int at = -1;
	Rng rng;
	void reset() {
		at = -1;
		rng.s = 0x5A11E7u;
	}
	/// The word said now (`again`: the voice asks for another, the note still held).
	int next(int phrase, int read, bool again) {
		const voix::Dictionary& d = voix::Dictionary::get();
		phrase = phrase < 0 ? 0 : (phrase >= voix::kPhraseCount ? voix::kPhraseCount - 1 : phrase);
		const int n = d.wordCount[phrase];
		if (read == R_RANDOM)
			return static_cast<int>(rng.uni() * static_cast<float>(voix::kWordCount) * 0.9999f);
		if (read == R_LOOP)
			at = 0;
		else if (read == R_PHRASE && !again)
			at = 0;
		else
			at++;
		at = n > 0 ? at % n : 0;
		return n > 0 ? d.words[phrase][at] : 0;
	}
};
/// SPEED 0..1: half to twice as fast.
inline float speedOf(float x) { return pow2(2.f * clampf(x, 0.f, 1.f) - 1.f); }

/// A chip in a synthesizer: the reader, the words asked again, the level.
template <class Chip>
struct Voice {
	Chip chip;
	Reader reader;
	int phraseNow = 2, readNow = 0;
	bool asked = false, first = true;
	void setSampleRate(float s) {
		chip.setSampleRate(s);
		reset();
	}
	void reset() {
		chip.reset();
		reader.reset();
		asked = first = true;
	}
	void start(bool) {
		if (first)  // the word said before any note, unheard: the first note begins the phrase
			reader.reset();
		first = false;
		asked = true;
	}
	float run(int phrase, int read) {
		phraseNow = phrase;
		readNow = read;
		chip.sing = read == R_SING || read == R_RANDOM;
		if (asked) {
			asked = false;
			chip.say(reader.next(phrase, read, false));
		}
		else if ((read == R_PHRASE || read == R_LOOP) && !chip.busy())
			chip.say(reader.next(phrase, read, true));
		return chip.next();
	}
};

}  // namespace paroles
}  // namespace moteurs
