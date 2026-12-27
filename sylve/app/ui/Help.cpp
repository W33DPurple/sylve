// The help of the machine shown, beside its panel: its card (guide/cards_en, cards_fr), examples one click
// starts, the words that are a button lit on the panel. An example goes into an empty scene, or into the one
// that plays when it is empty: nothing written is written over.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"

#include <filesystem>
#include <fstream>
#include <regex>

namespace shell {
using namespace kit;
using host::Host;
using host::Item;

namespace {
Host& H() { return host::get(); }
bool fr() { return H().helpFrench; }

// ----------------------------------------------------------------- the card

struct Example {
	std::string title;
	std::vector<std::string> asks;       // "gen DUB 7", without the '!'
	std::vector<std::pair<std::string, std::string>> says;  // "Listen", "the hats..."
	bool plays() const { return !asks.empty(); }
};
struct Part {
	enum Kind { SAY, HEAD, STEP, POINT, EXAMPLE } kind;
	std::string text;
	int n = 0;
};
struct Card {
	std::string name;
	std::vector<Part> parts;
	std::vector<Example> examples;
	bool read(const std::string& path) {
		*this = Card();
		std::ifstream f(std::filesystem::u8path(path));
		if (!f) return false;
		bool tries = false;
		for (std::string l; std::getline(f, l);) {
			l = string::trim(l);
			if (l.empty()) continue;
			if (l.rfind("### ", 0) == 0) {
				parts.push_back({Part::EXAMPLE, "", int(examples.size())});
				examples.push_back({l.substr(4), {}, {}});
				tries = true;
			}
			else if (l.rfind("## ", 0) == 0) parts.push_back({Part::HEAD, l.substr(3)}), tries = false;
			else if (l.rfind("# ", 0) == 0) name = l.substr(2);
			else if (tries && l[0] == '!') examples.back().asks.push_back(l.substr(1));
			else if (tries) {
				const size_t c = l.find(':');
				if (c != std::string::npos && c < 14 && l.find(' ') + 1 >= c) examples.back().says.push_back({string::trim(l.substr(0, c)), string::trim(l.substr(c + 1))});
				else examples.back().says.push_back({"", l});
			}
			else if (l.rfind("- ", 0) == 0) parts.push_back({Part::POINT, l.substr(2)});
			else if (std::isdigit(uint8_t(l[0])) && l.size() > 3 && l[1] == '.') parts.push_back({Part::STEP, string::trim(l.substr(2)), l[0] - '0'});
			else parts.push_back({Part::SAY, l});
		}
		return !name.empty();
	}
};
std::string slugOf(Item* i) { return i ? string::lowercase(i->m->model->slug) : ""; }
Item* shown() { return seveOpen() ? &H().seve : H().find(current()); }

// ------------------------------------------------------------- the examples

/// What the last example changed, to put it back.
struct Tried {
	int64_t id = -1;
	engine::Module* m = nullptr;
	std::string title;
	enum How { NONE, SCENE, HERE, KNOB, OWN } how = NONE;  // OWN: a verb of the machine that takes its time (appcore::Does)
	int from = -1, into = -1;
	std::vector<std::pair<int, float>> knobs;  // what the examples turned, and where it was
	int own = 0;                  // the examples done by the machine's own ask, one after the other
	std::vector<int> mine;        // the scenes the examples took, one after the other
	bool silent = false, ran = false;
	uint32_t mark = 0;            // that number when the last GEN was asked
	uint32_t start = 0, after = 0;  // the Undo of the machine before the first example, and once the last was there: the same number = nothing else done since
	std::string said;
	bool bad = false;
	// what is still to do, once the machine has answered
	int wait = 0;                 // 1: its GEN, then `into` launched, 2: a few frames, then the song, 5: a few frames, then what the turn made of the Undo, 3: the transport, then `verb`, 4: `verb` goes on
	int left = 0;
	std::string verb;
};
Tried tried;
/// Put back: the scenes of the examples are emptied once the machine has left them.
struct Later {
	int64_t id = -1;
	engine::Module* m = nullptr;
	int from = -1, left = 0;
	std::vector<int> clear;
	int undo = 0, gap = 0;  // the entries of Undo to take back first, one at a time
	bool rest = false;      // nothing played before
	int back = 0;           // it was on another scene (CHANT): there first, then stopped
	std::vector<std::pair<int, float>> knobs;
};
Later later;

std::string scene(int k) { return string::f("%c%d", 'A' + k / 8, k % 8 + 1); }
appcore::Does* doesOf(Item* i) { return dynamic_cast<appcore::Does*>(i->mw); }
Instrument* machineOf(Item* i) { return dynamic_cast<Instrument*>(i->m); }
void run(bool on) { core::Registry::get().transport.askRun(on); }
bool running() { return core::Registry::get().transport.running.load(); }

/// The scene the example goes into: the one that plays when it is empty, else the first empty one. -1: none.
int emptyScene(Instrument* m, int& playing) {
	const int n = std::min(32, m->patterns.count.load());
	const uint32_t used = m->patterns.used.load();
	playing = m->patterns.current.load();
	if (playing >= 0 && playing < n && !(used >> playing & 1)) return playing;
	for (int k = 0; k < n; k++)
		if (!(used >> k & 1)) return k;
	return -1;
}
/// The scene `k` for an example; the one that played before the first of them is kept.
std::string into(int k, int now) {
	if (tried.mine.empty()) tried.from = now;
	tried.into = k;
	if (tried.mine.empty() || tried.mine.back() != k) tried.mine.push_back(k);  // twice the same: clicked again before its bar
	return "In scene " + scene(k) + ", which was empty." + (now >= 0 && now != k ? " " + scene(now) + " is as it was." : "");
}

void tryIt(const Example& ex) {
	if (tried.wait > 2 || later.undo > 0 || later.gap > 0) return;
	Item* i = shown();
	Instrument* m = i ? machineOf(i) : nullptr;
	const Tried before = tried;
	tried = Tried();
	if (!i) return;
	auto no = [&](const std::string& s) { if (before.m == i->m) tried = before; tried.said = s, tried.bad = true, tried.title = ex.title; };  // what was tried before can still be put back
	tried.id = i->id, tried.m = i->m, tried.title = ex.title, tried.ran = running();
	if (m) tried.silent = m->patterns.silent.load();
	const bool chain = before.m == i->m && before.how != Tried::NONE && before.how != Tried::OWN && (!before.mine.empty() || !m || m->undoStamp() == before.after);
	if (chain) tried.mine = before.mine, tried.from = before.from, tried.start = before.start, tried.ran = before.ran, tried.silent = before.silent, tried.knobs = before.knobs, tried.own = before.own;
	else if (m) tried.start = m->undoStamp();
	bool play = false;
	for (const std::string& a : ex.asks) {
		const size_t s = a.find(' ');
		const std::string verb = a.substr(0, s), rest = s == std::string::npos ? "" : string::trim(a.substr(s + 1));
		if (verb == "play") play = true;
		else if (verb == "gen" && m) {
			const size_t b = rest.find(' ');
			const std::string style = rest.substr(0, b);
			const int seed = b == std::string::npos ? 1 : std::atoi(rest.c_str() + b);
			if (appcore::Does* d = doesOf(i); d && !m->rackGenHas()) {
				if (!d->appDo("gen", style.c_str(), seed, tried.said)) return no(tried.said.empty() ? "This machine has no GEN." : tried.said);
				tried.how = Tried::HERE, tried.wait = 2, tried.left = 12, tried.own++;
				continue;
			}
			const int g = core::rackgen::genreOfName(style.c_str());
			if (!m->rackGenHas()) return no("This machine has no GEN.");
			if (m->patterns.count.load() > 0 && m->rackIntoHas()) {
				int now = -1;
				const int k = emptyScene(m, now);
				if (k < 0) return no("Every scene is written: empty one first (right click on it). Nothing was changed.");
				tried.said = into(k, now), tried.how = Tried::SCENE;
				if (m->exampleHow() == Instrument::EX_ASK) m->askRack(core::RACKGEN_GEN, uint32_t(seed), g, k == now ? -1 : k);
				else m->askRack(core::RACKGEN_GEN, uint32_t(seed), g, k, core::rackgen::T_BOTH);  // the notes and the sound, whatever the machine's Target; it goes there itself, on the bar
				tried.wait = 1, tried.left = 900;
			}
			else {
				tried.mark = m->undoStamp();
				m->askRack(core::RACKGEN_GEN, uint32_t(seed), g);
				tried.how = Tried::HERE, tried.said = "Written. One Undo takes it back.";
				tried.wait = 1, tried.left = 400;
			}
			play = true;  // an example is there to be heard: EPINE's steps wait for the clock
		}
		else if (verb == "climate" && m) {
			appcore::Does* d = doesOf(i);
			int now = -1;
			const int k = emptyScene(m, now);
			if (k < 0) return no("Every scene is written: empty one first (right click on it). Nothing was changed.");
			std::string why;
			if (!d || !d->appDo("climate", rest.c_str(), k, why)) return no(why.empty() ? "No such climate." : why);
			tried.said = into(k, now), tried.how = Tried::SCENE, tried.wait = 5, tried.left = 30, play = true;
		}
		else if (verb == "set") {
			static const std::regex form("\"([^\"]+)\"\\s+(-?[0-9.]+)");
			std::smatch q;
			if (!std::regex_match(rest, q, form)) continue;
			const std::string name = q[1];
			bool found = false;
			for (engine::ParamQuantity* p : i->m->paramQuantities)
				if (p && p->name.rfind(name, 0) == 0 && (p->name.size() == name.size() || p->name[name.size()] == ' ')) {
					tried.how = tried.mine.empty() ? Tried::KNOB : Tried::SCENE, found = true;
					if (!tried.wait) tried.wait = 5, tried.left = 12;
					tried.knobs.push_back({p->paramId, p->getValue()});
					p->setDisplayValue(std::strtof(q[2].str().c_str(), nullptr));
					tried.said = name + " is at " + p->getDisplayValueString() + p->getUnit() + ".";
					break;
				}
			play = true;
			if (!found) return no("No control named " + name + ".");
		}
		else if (doesOf(i)) {
			play = true;
			tried.how = Tried::OWN, tried.verb = verb, tried.wait = 3, tried.left = tried.ran ? 1 : 30, tried.said = "...";
		}
	}
	if (play && !tried.ran) run(true);
}
Item* itemOf(int64_t id, engine::Module* m) {
	Item* i = H().find(id);
	if (!i && H().seve.id == id) i = &H().seve;
	return i && i->m == m ? i : nullptr;
}
void no(const std::string& s) { tried.said = s, tried.bad = true; }
/// Once a frame: what an example still has to do.
void follow() {
	if (later.m) {
		Item* i = itemOf(later.id, later.m);
		Instrument* m = i ? machineOf(i) : nullptr;
		if (m && later.undo > 0) {
			if (--later.gap > 0) return;
			later.gap = 5;
			if (panelButton(i->id, "UNDO", true)) {
				later.undo--;
				return;
			}
			later.undo = 0;
		}
		if (m && later.gap > 0) {  // taken back: where it was, unless the machine is there already
			if (--later.gap > 0) return;
			for (; !later.knobs.empty(); later.knobs.pop_back()) APP->engine->setParamValue(later.m, later.knobs.back().first, later.knobs.back().second);
			if (const int f = later.from; later.rest && f >= 0 && m->patterns.current.load() != f && later.back < 60 && (!running() || !(m->patterns.used.load() >> f & 1))) {
				if (!later.back++) m->patterns.ask(f);
				return void(later.gap = 1);
			}
			if (later.rest) m->patterns.askStop();
			else if (later.from >= 0 && m->patterns.current.load() != later.from) m->patterns.ask(later.from);
			return void(later = Later());
		}
		if (m && m->patterns.current.load() != later.from && --later.left > 0) return;
		if (m) for (int k : later.clear) m->patterns.askClear(k);
		later = Later();
	}
	if (!tried.wait) return;
	Item* i = itemOf(tried.id, tried.m);
	if (!i) return void(tried = Tried());
	Instrument* m = machineOf(i);
	if (tried.wait == 5) {
		if (--tried.left > 0) return;
		tried.wait = 0, tried.after = m ? m->undoStamp() : 0;
	}
	else if (tried.wait == 1) {
		const int did = m->rackDid.load();
		if (did == 2 && --tried.left > 0) return;
		if (did == 1 && tried.how == Tried::HERE && running() && m->undoStamp() == tried.mark && --tried.left > 0) return;  // ECORCE: its entry of Undo comes with the bar
		tried.wait = 0, tried.after = m->undoStamp();
		if (did != 1) return no("The machine left it as it was: something of it is held (HOLD, LOCK).");
		if (m->exampleHow() == Instrument::EX_ASK && tried.into >= 0 && m->patterns.current.load() != tried.into) m->patterns.ask(tried.into);  // the others are there already: a second launch would be a second Undo
	}
	else if (tried.wait > 2) {
		appcore::Does* d = doesOf(i);
		std::string s;
		bool ok = d != nullptr;
		if (tried.wait == 3) {
			if (--tried.left > 0) return;
			ok = ok && d->appDo(tried.verb.c_str(), "", 0, s);
			if (ok) return void((tried.wait = 4, tried.said = s));
		}
		else {
			if (ok && d->appDo("more", "", 0, s)) return;
			ok = ok && d->appDo("end", "", 0, s);
		}
		tried.wait = 0, tried.said = s, tried.bad = !ok;
		if (ok) return;
		tried.how = Tried::NONE;
		if (!tried.ran && running()) run(false);
	}
	else if (--tried.left <= 0) {
		std::string s;
		tried.wait = 0, tried.after = m->undoStamp();
		if (appcore::Does* d = doesOf(i)) d->appDo("play", "", 0, s);
	}
}
void putBack() {
	Item* i = itemOf(tried.id, tried.m);
	Instrument* m = i ? machineOf(i) : nullptr;
	std::string said = fr() ? "Tout est comme avant." : "As it was.", s;
	bool bad = false;
	auto turnBack = [&] { for (size_t k = tried.knobs.size(); k-- > 0;) APP->engine->setParamValue(i->m, tried.knobs[k].first, tried.knobs[k].second); };
	const bool due = m && tried.how == Tried::HERE && tried.wait == 1 && m->rackDid.load() == 1 && m->undoStamp() == tried.mark;  // written on the bar to come: one UNDO drops it
	const int n = m ? int((due ? tried.mark + 1 : tried.after) - tried.start) : 0;
	const bool alone = m && (due || (!tried.wait && m->undoStamp() == tried.after)) && n >= 0 && n <= 8;  // nothing else was done since
	const bool ownUndo = i && (i == &H().seve || (doesOf(i) && m && !m->rackGenHas()));
	if (alone && !ownUndo && ((tried.how == Tried::SCENE && n >= int(tried.mine.size())) || (tried.how == Tried::HERE && n > 0) || tried.how == Tried::KNOB)) {
		later.id = i->id, later.m = i->m, later.from = tried.from, later.rest = tried.silent && tried.how == Tried::SCENE, later.undo = n, later.gap = 1, later.knobs = tried.knobs;
	}
	else if (i && tried.how == Tried::KNOB) turnBack();
	else if (m && tried.how == Tried::SCENE) {
		turnBack();
		if (tried.from >= 0 && !tried.silent && std::find(tried.mine.begin(), tried.mine.end(), tried.from) == tried.mine.end()) {
			m->patterns.ask(tried.from);
			later.id = i->id, later.m = i->m, later.from = tried.from, later.clear = tried.mine, later.left = 400;  // a scene lands on its bar
		}
		else {
			m->patterns.askStop();
			for (int k : tried.mine) m->patterns.askClear(k);
		}
	}
	else if (i && tried.how == Tried::OWN) {
		if (appcore::Does* d = doesOf(i)) d->appDo("back", "", 0, s);
	}
	else if (m && tried.how == Tried::HERE) {
		if (m->undoStamp() != tried.after) said = "You changed other things since: UNDO, one at a time, goes back to it.", bad = true;
		else if (appcore::Does* d = doesOf(i); d && !m->rackGenHas()) for (int k = std::max(1, tried.own); k > 0; k--) d->appDo("undo", "", 0, s);
		else if (i == &H().seve) for (int k = std::max(1, n); k > 0; k--) seveUndo(false);
		else panelButton(i->id, "UNDO", true);
	}
	if (!tried.ran && running()) run(false);
	const std::string t = tried.title;
	tried = Tried();
	tried.title = t, tried.said = said, tried.bad = bad;
}

/// The guide in the browser, at a page: Windows forgets what follows # in the name of a file, a page of one line goes there.
void openGuide(const std::string& page) {
	std::string file = asset::system(fr() ? "Guide-FR.html" : "Guide.html");
	if (!system::exists(file)) file = asset::system("Guide.html");
	if (!system::exists(file)) return H().notice("The guide is not beside the program", true);
	std::string at;
	{
		std::ifstream f(std::filesystem::u8path(file), std::ios::binary);
		const std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		std::smatch q;  // "02_racine", "16b_epine"
		if (!page.empty() && page != "lessons" && std::regex_search(s, q, std::regex("data-vue=\"([0-9]+[a-z]?_(?:[a-z]+_)?" + (page == "pushcore" ? std::string("core") : page) + ")\""))) at = q[1];
		if (page == "lessons" && std::regex_search(s, q, std::regex("data-vue=\"(00_ab_[a-z]+)\""))) at = q[1];  // the first lessons
	}
#ifdef _WIN32
	std::string url = "file:///";
#else
	std::string url = "file://";  // the path brings the third one
#endif
	for (const char ch : file) {
		if (ch == '\\') url += '/';
		else if (std::isalnum(uint8_t(ch)) || std::strchr("/:._-", ch)) url += ch;
		else url += string::f("%%%02X", uint8_t(ch));
	}
	if (std::getenv("SYLVE_ESSAI")) return INFO("Guide: %s#%s", url.c_str(), at.c_str());  // no window of a browser during a test
	if (at.empty()) return system::openBrowser(file);
	const std::string hop = asset::user("guide.html");
	std::ofstream(std::filesystem::u8path(hop)) << "<!doctype html><meta charset=\"utf-8\"><title>Sylve</title><meta http-equiv=\"refresh\" content=\"0;url=" << url << "#" << at << "\"><a href=\"" << url << "#" << at << "\">Guide</a>\n";
	system::openBrowser(hop);
}

// ------------------------------------------------------------- the words lit

struct Target {
	Rect r;
	bool there = false, away = false;  // away: on another tab, the tab is lit
};
/// "SEQ tab" is "SEQ" where the panel has no such tab.
std::string bare(const std::string& word) { return word.size() > 4 && !word.compare(word.size() - 4, 4, " tab") ? word.substr(0, word.size() - 4) : ""; }
Target find(const std::string& word) {
	Target t;
	Item* i = shown();
	if (!i || word.empty()) return t;
	if (i->mw && i != &H().seve && i->mw->visible) {
		t.there = spot(word, t.r, 1, i->mw);
		if (t.there) return t;
		std::function<bool(widget::Widget*)> look = [&](widget::Widget* w) {
			if (auto* s = dynamic_cast<appcore::Spots*>(w))
				if (s->elsewhere(word.c_str(), t.r, false)) return true;
			for (widget::Widget* c : w->children)
				if (c->visible && look(c)) return true;
			return false;
		};
		if (look(i->mw)) return t.there = t.away = true, t;
	}
	if (const std::string s = bare(word); !s.empty()) return find(s);
	t.there = spot(word, t.r) && !helpBox().contains(t.r.getCenter());  // the window's own buttons
	return t;
}
void bring(const std::string& word) {
	Item* i = shown();
	if (!i || !i->mw) return;
	std::function<bool(widget::Widget*)> go = [&](widget::Widget* w) {
		Rect r;
		if (auto* s = dynamic_cast<appcore::Spots*>(w))
			if (s->elsewhere(word.c_str(), r, true)) return true;
		for (widget::Widget* c : w->children)
			if (c->visible && go(c)) return true;
		return false;
	};
	if (const std::string s = bare(word); !go(i->mw) && !s.empty()) bring(s);
}
std::string lit;  // the word under the mouse

/// Over the whole window, takes nothing: the frame around what the help speaks of.
struct Light : widget::TransparentWidget {
	void draw(const DrawArgs& a) override {
		if (lit.empty()) return;
		const Target t = find(lit);
		if (!t.there) return;
		const float beat = 0.5f + 0.5f * std::sin(system::getTime() * 6.0);
		const Rect r = t.r.grow(Vec(4 + 2 * beat, 4 + 2 * beat));
		kit::box(a.vg, r, hex(kAccent, 0.18f), 7.f);
		frame(a.vg, r, hex(kAccent), 7.f, 3.f);
		if (t.away) {
			const std::string s = fr() ? "dans cet onglet" : "in this tab";
			const float w = textW(a.vg, s, 14.f, true) + 16;
			const Rect q(Vec(math::clamp(r.getCenter().x - w / 2, 4.f, box.size.x - w - 4), r.pos.y - 26), Vec(w, 22));
			kit::box(a.vg, q, hex(kAccent), 5.f);
			text(a.vg, q.getCenter().x, q.getCenter().y, s, 14.f, hex(kGround), NVG_ALIGN_CENTER, true);
		}
	}
};

// ----------------------------------------------------------------- the pane

/// The card, folded at the width.
struct Page : widget::OpaqueWidget {
	struct Run { Rect r; std::string s; float size; bool bold; uint32_t color; int word; };
	struct Word { std::string s; int known = 0; };  // known: 1 no, 2 it is on the screen
	std::vector<Run> runs;
	std::vector<Word> words;
	std::vector<Btn*> own;
	NVGcolor hue;
	float y = 0.f, width = 0.f;
	int hover = -1, asked = 0;
	bool tabs = false;  // under "The tabs"

	void clear() {
		runs.clear(), words.clear(), hover = -1;
		for (Btn* b : own) removeChild(b), delete b;
		own.clear();
		y = 8.f;
	}
	/// `s` with its **bold** words from `x`, folded; `y` goes down.
	void say(const std::string& s, float x, float size, uint32_t color, float x0 = -1.f) {
		NVGcontext* vg = APP->window->vg;
		const float right = width - 14.f, high = std::round(size * 1.36f), space = textW(vg, " ", size) + 0.6f;
		float at = x0 >= 0.f ? x0 : x;
		bool bold = false, glue = true;
		for (size_t i = 0; i < s.size();) {
			size_t j = s.find("**", i);
			if (j == std::string::npos) j = s.size();
			const std::string part = s.substr(i, j - i);
			int w = -1;
			if (bold) {
				const bool tab = tabs || !s.compare(std::min(j + 2, s.size()), 4, " tab") || (i >= 9 && !s.compare(i - 9, 7, "onglet "));
				w = int(words.size()), words.push_back({part + (tab ? " tab" : "")});
			}
			for (size_t k = 0; k < part.size();) {
				if (part[k] == ' ') { glue = false, k++; continue; }
				size_t e = part.find(' ', k);
				if (e == std::string::npos) e = part.size();
				const std::string one = part.substr(k, e - k);
				const float len = textW(vg, one, size, bold);
				if (!glue && at > x) at += space;
				if (at + len > right && at > x && !glue) at = x, y += high;
				Run* last = runs.empty() ? nullptr : &runs.back();
				if (last && last->word == w && last->bold == bold && last->r.pos.y == y && !glue && at > x && last->size == size && last->color == color) {
					last->s += " " + one;  // one draw for the words that follow each other
					last->r.size.x = at + len - last->r.pos.x;
				}
				else runs.push_back({Rect(Vec(at, y), Vec(len, high)), one, size, bold, color, w});
				at += len, glue = true, k = e;
			}
			if (!part.empty() && part.back() == ' ') glue = false;
			bold = !bold, i = j + 2;
		}
		y += high;
	}
	Btn* put(float x, float w, float h, std::string label, Fn f) {
		Btn* b = button(this, x, y, w, h, std::move(label), std::move(f));
		own.push_back(b);
		return b;
	}
	void lay(const Card& c, float w) {
		clear();
		width = w, tabs = false;
		for (const Part& p : c.parts) switch (p.kind) {
			case Part::SAY: say(p.text, 14, 16.f, kText), y += 6; break;
			case Part::HEAD: tabs = p.text == "The tabs" || p.text == "Les onglets", y += 12, say(p.text, 14, 13.f, kDim), y += 5; break;
			case Part::STEP: runs.push_back({Rect(Vec(14, y), Vec(16, 21)), string::f("%d", p.n), 16.f, true, kAccent, -1}), say(p.text, 34, 15.f, kText), y += 6; break;
			case Part::POINT: runs.push_back({Rect(Vec(16, y), Vec(10, 20)), "·", 18.f, true, kAccent, -1}), say(p.text, 28, 15.f, kText), y += 4; break;
			case Part::EXAMPLE: {
				const Example ex = c.examples[p.n];
				const size_t head = runs.size();
				say(ex.title, 14, 17.f, kText), y += 3;
				for (size_t k = head; k < runs.size(); k++) runs[k].bold = true;
				if (ex.plays()) {
					const bool now = tried.title == ex.title;
					Btn* b = put(14, 92, 28, fr() ? "Essayer" : "Try it", [ex] { tryIt(ex), again = true; });
					b->tint = hex(kGreen), b->bold = true;
					b->tip = ex.asks[0] == "resamp" ? "It records the other machines into an empty slot, then plays them: nothing of yours is written over" : "It plays now, in an empty scene: nothing of yours is written over";
					if (now && tried.how != Tried::NONE) put(112, width - 126, 28, fr() ? "Remettre ce que j'avais" : "Put back what I had", [] { putBack(), again = true; });
					y += 33;
					if (now && !tried.said.empty()) say(tried.said, 14, 14.f, tried.bad ? kRed : kGreen), y += 2;
				}
				for (const auto& [who, what] : ex.says) {
					float x = 14;
					if (!who.empty()) runs.push_back({Rect(Vec(14, y), Vec(0, 20)), who, 14.f, true, kAccent, -1}), x = 14 + textW(APP->window->vg, who, 14.f, true) + 8;
					say(what, 14, 15.f, kText, x);
					y += 3;
				}
				y += 10;
				break;
			}
		}
		box.size = Vec(w, y + 10);
	}
	static bool again;  // laid once more: a button came or went
	int wordAt(Vec p) const {
		for (const Run& r : runs)
			if (r.word >= 0 && r.r.contains(p)) return r.word;
		return -1;
	}
	void step() override {
		// is it on the panel: one word a frame, up to four while the page is new
		for (int k = 0; k < 4 && helpOpen() && !words.empty(); k++) {
			Word& w = words[asked = (asked + 1) % int(words.size())];
			const bool fresh = !w.known;
			w.known = find(w.s).there ? 2 : 1;
			if (!fresh) break;
		}
		OpaqueWidget::step();
	}
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		hover = e.getTarget() == this ? wordAt(e.pos) : -1;
		lit = hover >= 0 ? words[hover].s : "";
		if (hover >= 0 && words[hover].known == 2) cursor(3);
	}
	void onLeave(const LeaveEvent& e) override { hover = -1, lit.clear(); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || e.getTarget() != this) return;
		if (const int w = wordAt(e.pos); w >= 0) bring(words[w].s);
	}
	void draw(const DrawArgs& a) override {
		for (const Run& r : runs) {
			const bool on = r.word >= 0 && r.word == hover, known = r.word >= 0 && words[r.word].known == 2;
			text(a.vg, r.r.pos.x, r.r.pos.y + r.r.size.y / 2, r.s, r.size, known ? (on ? hex(kText) : hue) : hex(r.color), NVG_ALIGN_LEFT, r.bold);
			if (known) kit::box(a.vg, Rect(Vec(r.r.pos.x, r.r.getBottom() - 2), Vec(r.r.size.x, 1)), alpha(hue, on ? 1.f : 0.4f), 0.f);
		}
		OpaqueWidget::draw(a);
	}
};
bool Page::again = false;

struct Edge : widget::OpaqueWidget {
	float grab = 0.f;
	void onHover(const HoverEvent& e) override { OpaqueWidget::onHover(e), cursor(2); }
	void onDragStart(const DragStartEvent& e) override { grab = H().helpWidth + APP->scene->mousePos.x; }
	void onDragMove(const DragMoveEvent& e) override { H().helpWidth = math::clamp(grab - APP->scene->mousePos.x, 280.f, 560.f), cursor(2); }
	void draw(const DrawArgs& a) override { kit::box(a.vg, Rect(Vec(0, 0), Vec(1, box.size.y)), hex(kLine), 0.f); }
};

struct Help : widget::OpaqueWidget {
	ui::ScrollWidget* scroll;
	Page* page;
	Edge* edge;
	Btn *shut, *tongue, *whole, *first;
	Card card;
	std::string slug = "-", path;
	bool french = false, found = false;
	float w = 0.f;
	Help() {
		scroll = new ui::ScrollWidget, addChild(scroll);
		page = new Page, scroll->container->addChild(page);
		scroll->hideScrollbars = false;
		shut = button(this, 0, 6, 28, 28, "×", [] { help(false); });
		shut->tip = "Close (H)", shut->size = 20.f;
		tongue = button(this, 0, 6, 34, 28, "", [] { H().helpFrench = !H().helpFrench; });
		tongue->dynamic = [] { return std::string(fr() ? "EN" : "FR"); };
		tongue->tip = "This help in the other language: English, French";
		whole = button(this, 10, 0, 10, 30, "", [this] { openGuide(slug); });
		whole->dynamic = [] { return std::string(fr() ? "Le guide entier" : "The whole guide"); };
		whole->tip = "In your browser, at the page of this machine";
		first = button(this, 10, 0, 10, 30, "", [] { openGuide("lessons"); });
		first->dynamic = [] { return std::string(fr() ? "Premières leçons" : "First lessons"); };
		first->tip = "In your browser: from an empty session to a track, with the mouse";
		edge = new Edge, addChild(edge);
	}
	void step() override {
		Item* i = shown();
		const std::string s = slugOf(i);
		if (s != slug || french != fr()) {
			if (s != slug) tried = Tried();
			slug = s, french = fr();
			found = !s.empty() && card.read(asset::system("guide/" + std::string(french ? "cards_fr/" : "cards_en/") + s + ".md"));
			if (!found && french) found = !s.empty() && card.read(asset::system("guide/cards_en/" + s + ".md"));
			scroll->offset = Vec(), lit.clear(), page->again = true;
			page->hue = i ? i->color : hex(kAccent);
		}
		follow();
		scroll->box = Rect(Vec(2, 40), Vec(box.size.x - 2, box.size.y - 40 - 44));
		static std::string said;  // an answer came: said under the example
		if (said != tried.said) said = tried.said, page->again = true;
		if (page->again || w != box.size.x) {
			page->again = false, w = box.size.x;
			if (!found) {
				card = Card();
				card.parts.push_back({Part::SAY, !i ? "Choose a machine on the left: its help is here." : fr() ? i->name + " n'a pas de fiche ici. Elle est dans le guide entier." : i->name + " has no page here. It is in the whole guide."});
			}
			page->lay(card, scroll->box.size.x - 12);
		}
		shut->box.pos.x = box.size.x - 36, tongue->box.pos.x = box.size.x - 74;
		const float half = (box.size.x - 26) / 2;
		whole->box = Rect(Vec(10, box.size.y - 37), Vec(half, 30)), first->box = Rect(Vec(16 + half, box.size.y - 37), Vec(half, 30));
		edge->box = Rect(Vec(), Vec(6, box.size.y));
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		Item* i = shown();
		text(a.vg, 16, 21, i ? i->name : "Help", 19.f, i ? i->color : hex(kText), NVG_ALIGN_LEFT, true, box.size.x - 100);
		kit::box(a.vg, Rect(Vec(0, 39), Vec(box.size.x, 1)), hex(kLine), 0.f);
		kit::box(a.vg, Rect(Vec(0, box.size.y - 44), Vec(box.size.x, 1)), hex(kLine), 0.f);
		OpaqueWidget::draw(a);
	}
};
Help* pane = nullptr;
}  // namespace

widget::Widget* createHelp() { return pane = new Help; }
widget::Widget* createLight() { return new Light; }
bool helpOpen() { return H().helpOpen; }
void help(bool on) {
	H().helpOpen = on;
	if (!on) lit.clear();
}
std::string helpWords() {
	std::string s;
	if (!pane) return s;
	for (const auto& w : pane->page->words) if (!find(w.s).there) s += (s.empty() ? "" : ", ") + w.s;
	return pane->slug + (pane->found ? "" : " (no card)") + ": " + (s.empty() ? "every word is on the screen" : "not on the screen: " + s);
}
std::string helpSaid() { return tried.said; }
int helpTry(int n) {
	if (!pane) return 0;
	int k = 0;
	for (const Example& ex : pane->card.examples) if (ex.plays() && ++k == n) tryIt(ex), Page::again = true;
	if (n == 0) putBack(), Page::again = true;
	return k;
}
Rect helpBox() { return pane && pane->visible ? pane->box : Rect(); }

}  // namespace shell
