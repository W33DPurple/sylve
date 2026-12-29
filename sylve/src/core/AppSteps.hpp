#pragma once
// (app) The steps of a machine as its page (app/ui/Page.cpp, res/pages) draws and sets them. A machine says once what one
// of its steps keeps: the words the page knows ("s" the semitones over the root, "v" the velocity, "p" the chance...),
// what one unit of each is worth there; then, on the audio thread, it puts its steps on the board when it publishes its
// panel, and does what the page asks (core::EA_STEP: one word of one step, with its Undo; core::EA_HEAD: the head of the
// sequence, "seq", "duo"). facades/Editor.hpp reads the board and writes the asks, the same for every machine.
// Pure C++17, no Rack header; nothing allocated after open().
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>

namespace appcore {

/// One word of a step. A name that ends in "[]", repeated, is a list on the page (the notes of a chord): kNoWord ends it.
/// A word alone at kNoWord: the step does not say it (null on the page).
struct StepWord {
	const char* name;
	float unit;  // the page's value = the step's * unit
};
constexpr int16_t kNoWord = -32768;
/// Three words every machine knows, on top of its own: the step cleared (its locks too); the step copied, locks and all,
/// from step `v` = line * 128 + step, as the lines were before the gesture; the line ends on this step.
constexpr int kStepClear = -1, kStepCopy = -2, kStepEnd = -3;
/// And two of a line: silent, heard alone (`v` 0 or 1).
constexpr int kLineMute = -4, kLineSolo = -5;
/// The conditions of a step as the pages list them: RACINE's list (racine::kCondNames: ALWAYS, 1:2 .. 4:4, FILL, !FILL, FIRST,
/// !FIRST, PRE, !PRE, 1:5 .. 8:8, LAST), then NEI, !NEI. From and to core::TrigCond (core/StepExtras.hpp), what the others use.
constexpr int kPageNei = 43;
inline int condToPage(int c) {
	constexpr int k[9] = {0, 10, 11, 14, 15, kPageNei, kPageNei + 1, 12, 13};
	return c < 0 ? 0 : c < 9 ? k[c] : c < 18 ? c - 8 : c < 45 ? c - 2 : 0;
}
inline int condOfPage(int p) {
	for (int c = 0; c < 45; c++)
		if (condToPage(c) == p)
			return c;
	return 0;
}

struct StepsBoard {
	static constexpr int kSteps = 128, kLines = 16, kHeads = 8;

	/// In the machine's constructor: its lines ("A", "B"; "T0".."T7"), the words of a step, the words of the head.
	void open(const char* const* lineNames, int lineCount, const StepWord* stepWords, int wordCount, const char* const* headNames = nullptr, int headCount = 0) {
		names = lineNames, lines = lineCount < kLines ? lineCount : kLines;
		words = stepWords, count = wordCount;
		heads = headNames, headsN = headCount < kHeads ? headCount : kHeads;
		cells = std::make_unique<std::atomic<int16_t>[]>(size_t(lines) * kSteps * size_t(count));
		for (size_t i = 0; i < size_t(lines) * kSteps * size_t(count); i++)
			cells[i].store(0, std::memory_order_relaxed);
		for (int i = 0; i < kLines; i++)
			title[i].store(0, std::memory_order_relaxed), flags[i].store(0, std::memory_order_relaxed), rev[i].store(1, std::memory_order_relaxed), length[i].store(16, std::memory_order_relaxed), playing[i].store(-1, std::memory_order_relaxed), root[i].store(-1, std::memory_order_relaxed);
		for (auto& h : head)
			h.store(-1, std::memory_order_relaxed);
	}
	bool ready() const { return cells != nullptr; }

	// --- UI thread
	int line(const char* name) const {
		for (int i = 0; i < lines; i++)
			if (!std::strcmp(names[i], name))
				return i;
		return -1;
	}
	int word(const char* name) const {
		for (int i = 0; i < count; i++)
			if (!std::strcmp(words[i].name, name))
				return i;
		return -1;
	}
	int headOf(const char* name) const {
		for (int i = 0; i < headsN; i++)
			if (!std::strcmp(heads[i], name))
				return i;
		return -1;
	}
	int at(int ln, int step, int w) const { return cells[place(ln, step, w)].load(std::memory_order_relaxed); }
	/// The key of EditorLink::lockStep for step `step` of line `line`; `element`: the line is an element of the machine too.
	int (*lockKey)(int line, int step) = [](int, int step) { return step; };
	bool element = false;
	uint32_t sent = 0;  // UI only: the asks (EA_STEP) so far
	/// A page is up: the machine keeps the board for the next second or two.
	void want() { wanted.store(400, std::memory_order_relaxed); }

	// --- audio thread
	/// Is a page up? Once a publication.
	bool asked() {
		const int w = wanted.load(std::memory_order_relaxed);
		if (w > 0)
			wanted.store(w - 1, std::memory_order_relaxed);
		return w > 0 && ready();
	}
	void put(int ln, int step, int w, int v) {
		std::atomic<int16_t>& c = cells[place(ln, step, w)];
		const int16_t n = static_cast<int16_t>(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
		if (c.load(std::memory_order_relaxed) != n)
			c.store(n, std::memory_order_relaxed), moved |= 1u << ln;
	}
	/// Its length, the step that plays (-1: none), the MIDI note of a step whose "s" is 0 (-1: a drum).
	void lineIs(int ln, int len, int now, int note) {
		if (length[ln].load(std::memory_order_relaxed) != len || root[ln].load(std::memory_order_relaxed) != note)
			moved |= 1u << ln;
		length[ln].store(len, std::memory_order_relaxed), root[ln].store(note, std::memory_order_relaxed), playing[ln].store(now, std::memory_order_relaxed);
	}
	/// What the line is called (8 letters), whether it is silent, heard alone.
	void lineSays(int ln, const char* name, bool mute, bool solo) {
		uint64_t n = 0;
		for (int i = 0; i < 8 && name && name[i]; i++)
			n |= uint64_t(uint8_t(name[i])) << (8 * i);
		const int f = (mute ? 1 : 0) | (solo ? 2 : 0);
		if (title[ln].load(std::memory_order_relaxed) != n || flags[ln].load(std::memory_order_relaxed) != f)
			moved |= 1u << ln;
		title[ln].store(n, std::memory_order_relaxed), flags[ln].store(f, std::memory_order_relaxed);
	}
	/// The last notes played, together or one by one: what a click on an empty step writes.
	void penIs(const int* notes, int n) {
		uint64_t p = 0;
		for (int i = 0; i < n && i < 8; i++)
			p |= uint64_t(uint8_t(notes[i] + 1)) << (8 * i);
		pen.store(p, std::memory_order_relaxed);
	}
	void headIs(int h, int state) { head[h].store(state, std::memory_order_relaxed); }
	/// The board says what the machine holds, every ask taken so far among it.
	void shown() {
		for (int i = 0; i < lines; i++)
			if (moved & (1u << i))
				rev[i].fetch_add(1, std::memory_order_release);
		moved = 0;
		done.store(taken, std::memory_order_release);
		up.store(true, std::memory_order_release);
	}

	const char* const* names = nullptr;
	const StepWord* words = nullptr;
	const char* const* heads = nullptr;
	int lines = 0, count = 0, headsN = 0;
	std::atomic<uint32_t> rev[kLines];
	std::atomic<int> length[kLines], playing[kLines], root[kLines], flags[kLines], head[kHeads];
	std::atomic<uint64_t> title[kLines], pen{0};  // pen: a byte a note, + 1
	std::atomic<bool> up{false};    // it was filled once
	std::atomic<uint32_t> done{0};  // the asks (EA_STEP) the board shows
	std::atomic<int> wanted{0};
	uint32_t taken = 0, moved = 0;  // audio only

private:
	size_t place(int ln, int step, int w) const { return (size_t(ln) * kSteps + size_t(step)) * size_t(count) + size_t(w); }
	std::unique_ptr<std::atomic<int16_t>[]> cells;
};

}  // namespace appcore
