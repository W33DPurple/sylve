#pragma once
// (app) What a machine's panel tells the window of the application: where a word is on the screen (the
// welcome, the help and the robot point at it), its pages, what the mouse holds; the menus of its steps
// and FORET's eight tracks for the page NOTES (app/ui/Notes.cpp). UI thread.
#include <rack.hpp>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace appcore {
struct Spots {
	virtual ~Spots() = default;
	/// The button, the tab or the control named `word`, in the window's own coordinates. False: not there.
	/// "#editor" = the whole editor of a panel.
	virtual bool spot(const char* word, rack::math::Rect& out) = 0;
	/// `word` is on a tab or a page not shown: where to click to go there; `go`: it comes to the front.
	virtual bool elsewhere(const char* word, rack::math::Rect& out, bool go) { (void) word, (void) out, (void) go; return false; }
	/// The button of the row under the tabs named `word`: is it there; pressed, as a click on it; its tooltip.
	virtual bool button(const char* word, bool press = false, std::string* tip = nullptr) { (void) word, (void) press, (void) tip; return false; }
	/// The pages of the tab shown: false = one only.
	virtual bool pages(int& now, int& all) { (void) now, (void) all; return false; }
	virtual void pageBy(int by) { (void) by; }
	/// What the control named `word` says now; "*": a line for each control whose positions are bare numbers.
	virtual bool says(const char* word, std::string& out) { (void) word, (void) out; return false; }
	/// Under the mouse: 1 = dragged up and down, 2 = dragged sideways, 0 = clicked.
	virtual int grip() const { return 0; }
	/// `r` of the widget `w`, in the window. False: nothing there.
	static bool place(rack::widget::Widget* w, rack::math::Rect r, rack::math::Rect& out) {
		if (r.size.x <= 0.f)
			return false;
		out = rack::math::Rect(w->getAbsoluteOffset(r.pos), r.size.mult(w->getAbsoluteZoom()));
		return true;
	}
	/// "#step 5" with `what` = "#step": 5, else 0.
	static int numbered(const char* word, const char* what) {
		const size_t n = std::strlen(what);
		return std::strncmp(word, what, n) || word[n] != ' ' ? 0 : std::atoi(word + n + 1);
	}
	/// "SEQ tab" is the tab SEQ, not the button of that name (CANOPEE has both): `out` = "SEQ".
	static bool tabWord(const char* word, char* out, size_t cap) {
		const size_t n = std::strlen(word);
		if (n < 5 || n - 4 >= cap || std::strcmp(word + n - 4, " tab"))
			return false;
		return std::memcpy(out, word, n - 4), out[n - 4] = 0, true;
	}
	/// The same word, capitals or not.
	static bool same(const char* a, const char* b) {
		for (; *a && *b; a++, b++)
			if ((*a >= 'a' && *a <= 'z' ? *a - 32 : *a) != (*b >= 'a' && *b <= 'z' ? *b - 32 : *b))
				return false;
		return !*a && !*b;
	}
};
/// A right click on the button GEN of a panel, module `id`: the window opens its styles.
inline void (*&genMenu())(int64_t) {
	static void (*f)(int64_t) = nullptr;
	return f;
}
/// The screen of a machine's steps: the menu of one, as a right click on it.
struct StepMenu {
	virtual ~StepMenu() = default;
	virtual void appStepMenu(int step) = 0;
};
/// What an example of the help asks by name, where the rack's own ask does not do it: "gen", "play" and
/// "undo" of SENTIER, "climate" of ROSEE (`n`: the seed, the scene it goes into). `said`: where it went, or why not.
/// One that takes its time (GRAINE's "resamp"): "more" is true while it goes on, then "end" = did it work; "back" undoes it.
struct Does {
	virtual ~Does() = default;
	virtual bool appDo(const char* verb, const char* word, int n, std::string& said) = 0;
};
/// The tracks of FORET.
struct Drums {
	virtual ~Drums() = default;
	static constexpr int kTracks = 8;
	struct Track {
		char name[12] = {};
		int length = 16, playing = -1, euclid = 0;
		bool muted = false, soloed = false;
		float meter = 0.f, flash = 0.f;
		NVGcolor color;
	};
	virtual int drumTrack() const = 0;
	virtual void drumInfo(int t, Track& out) const = 0;
	/// Bits 0-1: the velocity (0 off, 1 soft, 2, 3 loud), 2: it has locks, 3: it does not play each time.
	virtual uint8_t drumCell(int t, int i) const = 0;
	enum Op { SELECT, MUTE, SOLO, LAST, GROUP, GRAB, PUT, PAINT, WHEEL, UNDO };
	virtual void drumAsk(int op, int t, int i = -1, int a = 0, bool kept = false) = 0;
	virtual void drumSound(int t, int by) = 0;
	virtual std::string drumSoundName(int t) const = 0;
	virtual void drumSoundMenu(int t) = 0;
	virtual void drumStepMenu(int t, int i) = 0;
};
/// A tooltip said by a widget that is not a param.
struct Tip {
	rack::ui::Tooltip* t = nullptr;
	~Tip() { say(""); }
	void say(const std::string& s) {
		if (s.empty()) {
			if (t) {
				if (t->parent)
					t->parent->removeChild(t);
				delete t;
				t = nullptr;
			}
			return;
		}
		if (!t)
			APP->scene->addChild(t = new rack::ui::Tooltip);
		if (t->text != s)
			t->text = s;
	}
};
}  // namespace appcore
