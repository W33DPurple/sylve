#pragma once
// (app) What a small machine (KEYS, STEPS, CHORDS, TURING, CHANCE, GRAIN, KEYBED) gives the page the window shows in
// place of its panel (app/ui/Page.cpp, res/pages). It has no editor of its own: its settings are its Rack params, a
// SmallParam names each; and what it keeps besides them (LATCH, the energy of the strip, a division...), a SmallOwn each.
// facades/ParamSheet.hpp shows and sets the params. The rest crosses the threads here, by a core::EditorLink: the window
// asks, the machine does it at the start of its next sample (smallTick()), and says what it has. Its steps, where it has
// some, are on the board of the same link (core/AppSteps.hpp).
// tests/pages/liens.py reads the two tables of each machine: keep them as they are written, an entry a line.
// No Rack header; nothing allocated on the audio thread.
#ifdef PUSHRACK_APP
#include "Editor.hpp"

namespace appcore {
/// A Rack param on the page. "PROB#": `count` of them, from `param` on, one an element; "#" = 1..count.
struct SmallParam {
	const char* key;
	int param;
	int count = 1;
	const char* format = nullptr;  // what it says, of its value * scale; nullptr: Rack's own words
	float scale = 1.f;
	float (*of)(float v) = nullptr;  // where the machine makes something else of it (seconds): that, * scale. It never goes down
	void (*says)(float v, char* out, size_t size) = nullptr;  // where the machine has words of its own for it
};
/// A value the machine keeps itself.
struct SmallOwn {
	const char *key, *name;
	float min = 0.f, max = 1.f, def = 0.f;
	const char* const* words = nullptr;  // its positions, from `min` on; nullptr: a knob, or a number (`whole`)
	const char* format = "%.0f%%";
	float scale = 100.f;
	int count = 1;
	bool whole = false;
	bool stepped() const { return words || whole; }
};
inline constexpr const char* const kOffOn[] = {"OFF", "ON"};
template <typename T, int N>
const T* allOf(const T (&table)[N], int& n) {
	n = N;
	return table;
}

struct Small {
	static constexpr int kWide = 16;  // the most elements a setting has: the ref of element e of value n is n * kWide + e
	core::EditorLink editor;
	/// SEQ ON / OFF of its page, where it has a clock: the machine looks at it, and keeps it in its patch.
	bool seqOn = true;

	virtual ~Small() = default;
	/// The note switch beside a host, as in the guest's menu. CHORDS has one per side.
	/// -1: no switch, 0: on (bass), 1: lead, 2: off. UI thread.
	virtual int guestMode(int side, int set = -1) { return -1; }
	virtual const SmallParam* smallParams(int& n) const { n = 0; return nullptr; }
	virtual const SmallOwn* smallOwns(int& n) const { n = 0; return nullptr; }
	/// A value of what is chosen (GRAIN: of its slot): the element an Undo writes it in, whatever is chosen then. 0: none.
	virtual int undoPlace(int n) const { (void) n; return 0; }

protected:
	// --- audio thread
	virtual float ownGet(int n, int e) const { (void) n, (void) e; return 0.f; }
	/// `v`: in its range, on a position where it has some.
	virtual void ownSet(int n, int e, float v) { (void) n, (void) e, (void) v; }
	/// Anything else the page asks: a step (EA_STEP), a memory (EA_SCENE), a button (EA_ACTION).
	virtual void smallAsk(const core::EditAsk& ask) { (void) ask; }
	/// About a hundred times a second, and after each ask, before its own values: its steps on the board, what its buttons show.
	virtual void smallShow() {}
	/// In the constructor of a machine with a clock: SEQ ON / OFF; its lines of steps too, where it has some.
	void openSeq(const char* const* lines = nullptr, int lineCount = 0, const StepWord* words = nullptr, int wordCount = 0) {
		static constexpr const char* kHeads[1] = {"seq"};
		editor.steps.open(lines, lineCount, words, wordCount, kHeads, 1);
	}
	/// At the start of processAudio(), every sample.
	void smallTick() {
		core::EditAsk a;
		while (editor.take(a)) {
			smallWait_ = 0;
			if (a.op == core::EA_HEAD) {
				seqOn = a.b < 0 ? !seqOn : a.b != 0;
				continue;
			}
			if (a.op != core::EA_SET) {
				smallAsk(a);
				continue;
			}
			int n = 0;
			const SmallOwn* o = smallOwns(n);
			const int k = a.a / kWide, e = a.a % kWide;
			if (a.a < 0 || k >= n || (e >= o[k].count && !undoPlace(k)) || !std::isfinite(a.v))
				continue;
			float v = a.v < o[k].min ? o[k].min : a.v > o[k].max ? o[k].max : a.v;
			if (o[k].stepped())
				v = std::round(v);
			ownSet(k, e, v);
		}
		if (smallWait_-- > 0)
			return;
		smallWait_ = 480;
		smallShow();
		int n = 0;
		const SmallOwn* o = smallOwns(n);
		for (int k = 0; k < n; k++)
			for (int e = 0; e < o[k].count; e++)
				editor.show(k * kWide + e, ownGet(k, e));
		if (editor.steps.headsN > 0)
			editor.steps.headIs(0, seqOn);
	}

private:
	int smallWait_ = 0;
};
}  // namespace appcore
#endif
