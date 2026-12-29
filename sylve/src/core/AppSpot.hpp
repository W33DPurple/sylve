#pragma once
// (app) What a machine's panel tells the window of the application: where a word is on the screen (the
// welcome, the help and the robot point at it), its pages, what the mouse holds; the menus of its steps
// and FORET's eight tracks for the page NOTES (app/ui/Notes.cpp). UI thread.
#include <rack.hpp>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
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
/// (voies) The head of a column of SESSION, module `id`: the window opens the list of the channels.
inline void (*&channelMenu())(int64_t) {
	static void (*f)(int64_t) = nullptr;
	return f;
}
/// (app) A machine named on a page (SESSION, KNOBS): the window shows module `id`.
inline void (*&openMachine())(int64_t) {
	static void (*f)(int64_t) = nullptr;
	return f;
}
/// (app) The page of PUSH CORE: module `id` goes to channel `ch` (0..15) of the mixer, in Undo; what leaves the console now, volts.
inline void (*&putMachine())(int64_t, int) {
	static void (*f)(int64_t, int) = nullptr;
	return f;
}
/// (1.6) Two channels of the mixer have just exchanged all they carry (appcore::swapChannels): the audio tracks follow.
inline void (*&channelsSwapped())(int, int) {
	static void (*f)(int, int) = nullptr;
	return f;
}
inline float (*&mainPeak())(bool right) {
	static float (*f)(bool) = nullptr;
	return f;
}
/// A right click on the button GEN of a panel, module `id`: the window opens its styles.
inline void (*&genMenu())(int64_t) {
	static void (*f)(int64_t) = nullptr;
	return f;
}
/// (1.6) What Ctrl + Z undoes while the mouse is over a widget that has an Undo of its own (a picture drawn): set
/// when the mouse comes in, emptied when it leaves. False: the window's own Undo.
inline std::function<bool(bool redo)>& undoHere() {
	static std::function<bool(bool)> f;
	return f;
}
/// UNDO (1) or REDO (2) pressed on the page of a machine whose panel has no such button: what Ctrl + Z does, once the
/// page is done with its click (app/ui/Undo.cpp): the machine may go, its page with it.
inline int& undoWanted() {
	static int w = 0;
	return w;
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
/// A word typed for a button of a page (a name, a phrase): a small window where the mouse is. Enter = `done`, which says what
/// is wrong ("" = nothing, it closes); Escape leaves it. `caps`: a name of the Push, capitals and the signs it can write.
struct WordField : rack::ui::TextField {
	std::function<std::string(const std::string&)> done;
	rack::ui::MenuLabel* why = nullptr;
	size_t most = 8;
	bool caps = true, taken = false;
	void close() {
		if (rack::ui::MenuOverlay* o = getAncestorOfType<rack::ui::MenuOverlay>())
			o->requestDelete();
	}
	void step() override {
		if (!taken) {  // after the click that opened it, which chooses what it was on
			taken = true;
			APP->event->setSelectedWidget(this);
			selectAll();
		}
		rack::ui::TextField::step();
	}
	void onChange(const ChangeEvent& e) override {
		std::string t;
		for (char c : text) {
			if (caps && c >= 'a' && c <= 'z')
				c = static_cast<char>(c - 'a' + 'A');
			const bool good = caps ? (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c && std::strchr(" -_+!#", c)) : c >= 32 && c < 127;
			if (good && t.size() < most)
				t += c;
		}
		if (t != text) {
			const int at = cursor;
			text = t;
			cursor = selection = std::min(at, static_cast<int>(t.size()));
		}
		rack::ui::TextField::onChange(e);
	}
	void onSelectKey(const SelectKeyEvent& e) override {
		if (e.action == GLFW_PRESS && (e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER)) {
			const std::string wrong = done ? done(text) : std::string();
			if (wrong.empty())
				close();
			else if (why)
				why->text = wrong;
			e.consume(this);
			return;
		}
		if (e.action == GLFW_PRESS && e.key == GLFW_KEY_ESCAPE) {
			close();
			e.consume(this);
			return;
		}
		rack::ui::TextField::onSelectKey(e);
	}
};
inline void typeWord(const std::string& title, const std::string& now, size_t most, bool caps, std::function<std::string(const std::string&)> done) {
	rack::ui::Menu* menu = rack::createMenu();
	menu->addChild(rack::createMenuLabel(title));
	WordField* f = new WordField;
	f->box.size.x = most > 12 ? 320.f : 160.f;
	f->most = most;
	f->caps = caps;
	f->text = now;
	f->done = done;
	f->why = rack::createMenuLabel("Enter = done, Escape = as it was");
	menu->addChild(f);
	menu->addChild(f->why);
}
/// The tracks of FORET.
struct Drums {
	virtual ~Drums() = default;
	static constexpr int kTracks = 8;
	struct Track {
		char name[12] = {};
		int length = 16, playing = -1, euclid = 0;
		int num = 1, den = 1;  // its SPEED (a step = den / num sixteenths)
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
/// A menu its own right click opens on one of the things it shows ("section", "song", "source"), for the page of the machine:
/// opened as a click would, read out of sight. False: not this one's.
struct Menus {
	virtual ~Menus() = default;
	virtual bool menuOf(const char* what, int n) = 0;
};
/// A tooltip said by a widget that is not a param.
struct Tip {
	/// Over the mouse when what it names has buttons right under it.
	struct Bubble : rack::ui::Tooltip {
		bool above = false;
		void step() override {
			Tooltip::step();
			if (!above || !parent)
				return;
			box.pos.y = APP->scene->getMousePos().y - box.size.y - 12.f;
			box = box.nudge(parent->box.zeroPos());
		}
	};
	Bubble* t = nullptr;
	bool above = false;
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
			APP->scene->addChild(t = new Bubble);
		t->above = above;
		if (t->text != s)
			t->text = s;
	}
};
}  // namespace appcore
