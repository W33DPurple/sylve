#pragma once
// (lot 21, 2026-12-28) MY 1 .. MY 8: the eight phrases of SOURCE written by hand (CANOPEE and
// POLLEN have them too, on the same engines). Pure C++17, no Rack header.
//
// set() reads a line (Spelling.hpp), cuts its words in syllables, analyses each for the chip
// SPELL (moteurs/Lpc.hpp), puts it all in a book and shows the book: it allocates, it takes some
// milliseconds: the thread of the window, never the audio's. The audio thread opens the
// book for the time of a word (Open): no lock, nothing freed under it (the book of before is
// thrown away once nobody reads it).
#include "Spelling.hpp"
#include "../moteurs/Lpc.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace voix {

constexpr int kMine = 8;                       // MY 1 .. MY 8, after the sixteen of the house
constexpr int kMineChars = 240;                // letters in one
constexpr int kMineWords = 48, kMineSyllables = 96;
constexpr int kAllPhrases = kPhraseCount + kMine;
constexpr const char* kPhraseStepsAll = "DIGITS|COUNT|TEKNO|ACID|PSY|RAVE|ROBOT|SPELL|ELEMENTS|PLUR|BOOM|VOWELS|TRIBE|DARK|UP|YESNO|"
                                        "MY 1|MY 2|MY 3|MY 4|MY 5|MY 6|MY 7|MY 8";

/// A thing said at once: as phonemes, as frames of the chip, as it reads on a display.
struct Spoken {
	Unit unit;
	moteurs::lpc::Word chip;
	char name[9] = {};
};
struct MinePhrase {
	std::string text;               // as it was typed
	std::vector<Spoken> words, sylls;
};
struct MineBook {
	MinePhrase p[kMine];
};

struct Mine {
	~Mine() { delete now_.load(); }
	Mine() = default;
	Mine(const Mine&) = delete;
	Mine& operator=(const Mine&) = delete;

	/// The book, open while this lives.
	struct Open {
		const Mine* m;
		const MineBook* book = nullptr;
		explicit Open(const Mine* mine) : m(mine) {
			if (m) {
				m->readers_.fetch_add(1);
				book = m->now_.load();
			}
		}
		~Open() {
			if (m)
				m->readers_.fetch_sub(1);
		}
		Open(const Open&) = delete;
		Open& operator=(const Open&) = delete;
		/// Phrase `phrase` of the list (kPhraseCount and over), nullptr = nothing written there.
		const MinePhrase* phrase(int phrase) const {
			const int k = phrase - kPhraseCount;
			return book && k >= 0 && k < kMine && !book->p[k].words.empty() ? &book->p[k] : nullptr;
		}
	};
	/// How many times a line has changed (the display).
	int serial() const { return serial_.load(std::memory_order_relaxed); }

	// --- the thread of the window ------------------------------------------------------------
	std::string text(int k) const {
		std::lock_guard<std::mutex> lock(mu_);
		const MineBook* b = now_.load();
		return b && k >= 0 && k < kMine ? b->p[k].text : std::string();
	}
	bool any() const {
		std::lock_guard<std::mutex> lock(mu_);
		const MineBook* b = now_.load();
		for (int k = 0; b && k < kMine; k++)
			if (!b->p[k].text.empty())
				return true;
		return false;
	}
	void set(int k, const std::string& text) {
		if (k < 0 || k >= kMine)
			return;
		std::string t[kMine];
		for (int i = 0; i < kMine; i++)
			t[i] = i == k ? text : this->text(i);
		setAll(t);
	}
	void setAll(const std::string* text) {
		std::lock_guard<std::mutex> lock(mu_);
		const MineBook* was = now_.load();
		std::unique_ptr<MineBook> b(new MineBook);
		bool same = was != nullptr, some = false;
		for (int k = 0; k < kMine; k++) {
			const std::string t = trimmed(text[k]);
			some = some || !t.empty();
			if (was && was->p[k].text == t)
				b->p[k] = was->p[k];
			else {
				same = false;
				b->p[k] = made(t);
			}
		}
		if (same || (!was && !some))
			return;
		old_.emplace_back(now_.exchange(b.release()));
		serial_.fetch_add(1, std::memory_order_relaxed);
		// Whoever opens from here on opens the new one: with no reader now, nobody holds an old one.
		if (readers_.load() == 0)
			old_.clear();
	}
	/// `text` as it is said, in phonemes ("[HH AH L OW1] [W ER1 L D]"): what one corrects a word in.
	static std::string phonemes(const std::string& text) {
		std::string out;
		for (const spelling::Said& s : spelling::read(text)) {
			out += out.empty() ? "" : " ";
			if (s.longer) {
				out += "~";
				continue;
			}
			out += "[";
			for (int i = 0; i < s.unit.n; i++) {
				out += i ? " " : "";
				out += kPhonemes[s.unit.ph[i]].name;
				out += s.unit.loud[i] ? "1" : "";
			}
			out += "]";
		}
		return out;
	}
	/// A line as it is said, without keeping it (the panel).
	static MinePhrase made(const std::string& text) {
		MinePhrase p;
		p.text = text;
		for (const spelling::Said& s : spelling::read(text)) {
			if (static_cast<int>(p.sylls.size()) >= kMineSyllables)
				break;
			if (s.longer) {  // "~": the vowel before, on a note more
				if (p.sylls.empty())
					continue;
				Unit u;
				const Unit& before = p.sylls.back().unit;
				for (int i = 0; i < before.n; i++)
					if (vowelKind(before.ph[i])) {
						u.ph[0] = before.ph[i];
						u.loud[0] = u.n = 1;
					}
				u.started = true;
				if (u.n)
					p.sylls.push_back(spoken(u, "~"));
				continue;
			}
			if (static_cast<int>(p.words.size()) >= kMineWords)
				break;
			p.words.push_back(spoken(s.unit, s.text));
			Unit cut[Unit::kMax];
			const int n = syllablesOf(s.unit, cut, Unit::kMax);
			for (int i = 0; i < n && static_cast<int>(p.sylls.size()) < kMineSyllables; i++)
				p.sylls.push_back(spoken(cut[i], s.text));
		}
		return p;
	}

private:
	static std::string trimmed(const std::string& s) {
		size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
		std::string t = a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
		size_t n = std::min<size_t>(t.size(), kMineChars);
		while (n > 0 && n < t.size() && (static_cast<unsigned char>(t[n]) & 0xC0) == 0x80)
			n--;  // never the half of a letter
		t.resize(n);
		return t;
	}
	static Spoken spoken(const Unit& u, const std::string& name) {
		Spoken s;
		s.unit = u;
		moteurs::lpc::analyse(u, s.chip);
		for (size_t i = 0; i < 8 && i < name.size(); i++)
			s.name[i] = name[i];
		return s;
	}
	std::atomic<const MineBook*> now_{nullptr};
	mutable std::atomic<int> readers_{0};
	std::atomic<int> serial_{0};
	mutable std::mutex mu_;
	std::vector<std::unique_ptr<const MineBook>> old_;
};

/// What the engines read: PHRASE's words or syllables, the house's or his. `Say` says one:
/// say(int unit of the dictionary) or say(const Unit&, const lpc::Word&).
struct Reading {
	const Mine* mine = nullptr;
	template <class T>
	static auto sayTo(T& t, const Spoken& s, int) -> decltype(t.say(s.unit, s.chip)) { t.say(s.unit, s.chip); }
	template <class T>
	static void sayTo(T& t, const Spoken& s, long) { t.say(s.unit); }
	/// How many words (or `sylls`, syllables) in phrase `p`. A line with nothing written is one AAH: a sound
	/// of the bank that says MY 3 is never mute in a session that has none.
	int count(int p, bool sylls) const {
		const Dictionary& d = Dictionary::get();
		if (p < kPhraseCount)
			return p < 0 ? 0 : (sylls ? d.syllCount[p] : d.wordCount[p]);
		const Mine::Open o(mine);
		const MinePhrase* m = o.phrase(p);
		return m ? static_cast<int>(sylls ? m->sylls.size() : m->words.size()) : mine ? 1 : d.wordCount[1];
	}
	/// Says word `k` (any number: the phrase goes round).
	template <class T>
	void say(T& t, int p, int k, bool sylls) const {
		const Dictionary& d = Dictionary::get();
		if (p < kPhraseCount) {
			const int n = p < 0 ? 0 : (sylls ? d.syllCount[p] : d.wordCount[p]);
			if (n > 0)
				t.say(sylls ? d.sylls[p][((k % n) + n) % n] : d.words[p][((k % n) + n) % n]);
			return;
		}
		const Mine::Open o(mine);
		const MinePhrase* m = o.phrase(p);
		if (!mine) {  // a render apart, to measure a level (FirstLevel.hpp): any words do
			t.say(d.words[1][k & 3]);
			return;
		}
		if (!m) {
			t.say(wordIndex("AAH"));
			return;
		}
		const std::vector<Spoken>& v = sylls ? m->sylls : m->words;
		const int n = static_cast<int>(v.size());
		if (n > 0) {
			const Spoken& s = v[static_cast<size_t>(((k % n) + n) % n)];
			sayTo(t, s, 0);
		}
	}
	/// Word `k` of phrase `p` in letters ("--": none).
	void name(int p, int k, char* out, size_t size) const {
		const Dictionary& d = Dictionary::get();
		out[0] = 0;
		if (p >= 0 && p < kPhraseCount) {
			if (d.wordCount[p] > 0)
				std::snprintf(out, size, "%s", kWords[d.words[p][k % d.wordCount[p]]].word);
		}
		else {
			const Mine::Open o(mine);
			if (const MinePhrase* m = o.phrase(p))
				std::snprintf(out, size, "%s", m->words[static_cast<size_t>(k) % m->words.size()].name);
		}
		if (!out[0])
			std::snprintf(out, size, "%s", "--");
	}
};

}  // namespace voix
