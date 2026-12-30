#pragma once
// (app) What the page of a machine (app/ui/Page.cpp, res/pages) has of its panel: every setting of its table with its
// value, its words, its menus; a step's own values; the steps themselves. The panel does the work as it did when it was
// seen: the same asks, the same Undo. UI thread.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace core {
struct EditorLink;
}
namespace appcore {
struct SheetCell {
	const char *key = "", *prefix = "", *name = "";
	char page[24] = {};
	int enc = 0, element = 0;
	float min = 0.f, max = 1.f, def = 0.f;
	bool stepped = false;
	int commonSlot = -1;
};
/// The settings: facade::EditorWidget.
struct Sheet {
	virtual ~Sheet() = default;
	/// How many; `key` changes when they are others (a family of sounds, another engine): read them again.
	virtual int sheetCount(uint32_t& key) = 0;
	virtual void sheetCell(int n, SheetCell& out) = 0;
	/// Its value (the step's own one while a step is edited); `played`: where something moves it now, else the same.
	/// Bits: 1 = the step edited has its own, 2 = something moves it, 4 = it does nothing now.
	virtual int sheetValue(int n, float& v, float& played) = 0;
	/// Set by hand; `first`: a new gesture, another entry of Undo. sheetEnd(): the hand let go.
	virtual void sheetSet(int n, float v, bool first) = 0;
	virtual void sheetEnd() = 0;
	virtual void sheetWords(int n, float v, char* out, size_t size) = 0;
	/// Its number among the settings a source can move (core::ModTable), -1: nothing moves it.
	virtual int sheetMod(int n) { (void) n; return -1; }
	/// The step edited plays it as the other steps again.
	virtual void sheetUnlock(int n) = 0;
	/// The menu of a right click on it, at the mouse; `list`: its positions.
	virtual void sheetMenu(int n, bool list) = 0;
	virtual void sheetElement(int element) = 0;
	virtual int sheetElementNow() const { return 0; }
	/// Its buttons, those of the bar and of the tabs ("GEN", "MUTATE", "UNDO"...): the name of the n-th, nullptr past the
	/// last; `state`: what it shows (a toggle: lit). sheetPress(): as a click on it does. False: no such button.
	virtual const char* sheetButton(int n, int& state) = 0;
	virtual bool sheetPress(const char* name) = 0;
	/// The asks of the panel, the scenes among them; nullptr in the browser.
	virtual core::EditorLink* sheetLink() = 0;
};
/// The steps, as the page writes them: a JSON object a step ({"on":1,"s":3,"v":100...}). Of the board of the machine
/// (core/AppSteps.hpp), or of its own screen. `line`: the name of one, stepsLine() ("A", "B" of RACINE, "T0".."T7" of FORET,
/// "C" the chords, "M" the melody): the page knows them by it.
struct Steps {
	virtual ~Steps() = default;
	/// The name of its n-th line; nullptr past the last.
	virtual const char* stepsLine(int n) { (void) n; return nullptr; }
	/// Changes with any step of the line, its length, the pattern shown. 0: no such line, or what was asked is on its way.
	virtual uint32_t stepsKey(const char* line) = 0;
	/// The whole line, a text a step, and its length.
	virtual void stepsRead(const char* line, std::vector<std::string>& json, int& length) = 0;
	virtual int stepsPlaying(const char* line) = 0;
	/// The words of it that change ({"v":90}); "x":1 clears it first, "cp":n copies step n % 128 of line n / 128 there first,
	/// "end":1 ends the line on it, "mute", "solo" are the line's.
	/// `first`: a new gesture, another entry of Undo.
	virtual void stepsWrite(const char* line, int step, const std::string& json, bool first) = 0;
	/// The step whose own settings the knobs set from now on; -1: none, they set them all.
	virtual void stepsLock(const char* line, int step) = 0;
	/// What that line is called ("KICK"; "" = it has no name), `flags`: 1 it is silent, 2 it is heard alone.
	virtual std::string stepsTitle(const char* line, int& flags) { (void) line; flags = 0; return ""; }
	/// The last notes played, a byte a note, + 1 (0: none said): what a click on an empty step writes.
	virtual uint64_t stepsPen() { return 0; }
	/// The MIDI note of a step of that line whose "s" is 0 (the root of the key in it), -1: it has none (a drum).
	virtual int stepsNote(const char* line) { (void) line; return -1; }
	/// What the head of the sequence does, by a word: "seq" (it plays or not), "duo"... `arg` as the word wants it.
	/// False: this machine has not that one. stepsState(): what it is now, -1 = it has not that one.
	virtual bool stepsDo(const char* what, int arg) { (void) what, (void) arg; return false; }
	virtual int stepsState(const char* what) { (void) what; return -1; }
};
}  // namespace appcore
