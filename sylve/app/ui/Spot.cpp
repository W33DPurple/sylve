// A word of the screen, and where it is: a row of the menu open, a button of the shell, a word of a machine's
// panel (src/core/AppSpot.hpp). The robot clicks by it, the help lights by it.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSpot.hpp"

namespace shell {
using namespace kit;

namespace {

struct Find {
	std::string word, given;
	bool start = false;  // the first letters are enough
	std::vector<Rect> got;
	Rect screen;

	static std::string plain(std::string s) {
		static const std::string kDown = "▾";
		if (s.size() >= 3 && s.compare(s.size() - 3, 3, kDown) == 0) s.resize(s.size() - 3);
		return string::lowercase(string::trim(s));
	}
	bool same(const std::string& s) const {
		const std::string p = plain(s);
		return !p.empty() && (start ? p.rfind(word, 0) == 0 : p == word);
	}
	struct Far { Rect at, over; };
	std::vector<Far> far_;  // there, but out of what a scrolled page or a tall menu shows: where to turn the wheel
	void add(Widget* w, Rect r) {
		if (!(r.size.x > 0.f && r.size.y > 0.f)) return;
		Rect seen = screen;
		Widget* roll = nullptr;
		for (Widget* p = w->parent; p; p = p->parent) {
			const bool page = dynamic_cast<ui::ScrollWidget*>(p) || dynamic_cast<ui::Menu*>(p);
			if (page) seen = seen.intersect(of(p));
			if (!roll && page) roll = p;
		}
		if (seen.contains(r.getCenter())) got.push_back(r);
		else if (roll) far_.push_back({r, of(roll).intersect(screen)});
	}
	static Rect of(Widget* w) {
		const Vec a = w->getAbsoluteOffset(Vec()), b = w->getAbsoluteOffset(w->box.size);
		return Rect(a, b.minus(a));
	}
	void walk(Widget* w) {
		if (auto* b = dynamic_cast<Btn*>(w)) {
			if (same(b->dynamic ? b->dynamic() : b->label)) add(w, of(w));
		}
		else if (auto* m = dynamic_cast<ui::MenuItem*>(w)) {
			if (same(m->text)) add(w, of(w));
		}
		if (auto* s = dynamic_cast<appcore::Spots*>(w); s && !start) {
			Rect r;
			if (s->spot(given.c_str(), r)) add(w, r);
		}
		for (Widget* c : w->children) if (c->visible) walk(c);
	}
};

}  // namespace

bool spot(const std::string& word, Rect& out, int nth, Widget* in, Rect* wheel) {
	if (!APP->scene || word.empty()) return false;
	Widget* from = in ? in : APP->scene;
	if (!in)
		for (Widget* c : APP->scene->children) if (dynamic_cast<ui::MenuOverlay*>(c) || c == finderTop()) from = c;  // it covers the rest
	Find f;
	f.screen = APP->scene->box.zeroPos();
	f.given = word, f.word = Find::plain(word);
	for (bool start : {false, true}) {
		f.start = start, f.got.clear(), f.far_.clear(), f.walk(from);
		if (int(f.got.size()) >= nth) return out = f.got[nth - 1], true;
		if (wheel && nth == 1 && !f.far_.empty()) return out = f.far_[0].at, *wheel = f.far_[0].over, false;
	}
	return false;
}

bool panelSays(const std::string& word, std::string& out) {
	host::Item* i = host::get().find(current());
	std::function<bool(Widget*)> look = [&](Widget* w) {
		if (auto* s = dynamic_cast<appcore::Spots*>(w); s && (out.clear(), s->says(word.c_str(), out)) && !out.empty()) return true;  // empty: a panel that does not know the word
		for (Widget* c : w->children) if (c->visible && look(c)) return true;
		return false;
	};
	return i && ((i->mw && look(i->mw)) || ((word.rfind("strip ", 0) == 0 || word.rfind("bus ", 0) == 0) && look(APP->scene)));  // "strip DEPTH": the MIXER's
}

}  // namespace shell
