// The help, beside what one plays. A search over every setting of every machine (res/guide/index.txt, made by
// tests/pages/index.mjs) and every question: SHOW ME opens the place and lights the button. The questions of where one
// is (res/guide/howto_en.md), done gesture by gesture, each one lit until it is made. Then the card of the machine shown
// (guide/cards_en, cards_fr): examples one click starts, the words that are a button lit on the panel. An example goes
// into an empty scene, or into the one that plays when it is empty: nothing written is written over.
#include "Kit.hpp"
#include "Shell.hpp"
#include "../engine/Arrangement.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/theory/Theory.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>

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
Item* shown() { return !seveOpen() ? H().find(current()) : H().seve.m ? &H().seve : nullptr; }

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
	const bool chain = before.m == i->m && before.how != Tried::NONE && before.how != Tried::OWN && (before.wait || !m || m->undoStamp() == before.after);  // changed by hand since: another one starts from there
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
		if (!page.empty() && std::regex_search(s, q, std::regex("data-vue=\"([0-9]+[a-z]?_(?:[a-z]+_)?" + (page == "pushcore" ? std::string("core") : page) + ")\""))) at = q[1];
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

// ------------------------------------- the questions (res/guide/howto_en.md), the index (index.txt)

/// `s` cut at each `c`, the parts trimmed; an empty one stays.
std::vector<std::string> cut(const std::string& s, char c) {
	std::vector<std::string> v;
	for (size_t i = 0;;) {
		const size_t j = s.find(c, i);
		v.push_back(string::trim(s.substr(i, j == std::string::npos ? j : j - i)));
		if (j == std::string::npos) return v;
		i = j + 1;
	}
}
/// "TAB>PAGE" or "TAB>PAGE>NAME" in its parts; a plain name, "A>B" included: nothing.
std::vector<std::string> path(const std::string& w) {
	const size_t a = w.find('>');
	if (a == std::string::npos || a < 2) return {};
	const size_t b = w.find('>', a + 1);
	if (b == std::string::npos) return {w.substr(0, a), w.substr(a + 1)};
	return {w.substr(0, a), w.substr(a + 1, b - a - 1), w.substr(b + 1)};
}
/// Small letters, no accent, a space for the rest.
std::string plain(const std::string& s) {
	static const char kLatin[] = "aaaaaaaceeeeiiiidnooooo ouuuuy saaaaaaaceeeeiiiidnooooo ouuuuy y";  // U+00C0 to U+00FF
	std::string r;
	for (size_t k = 0; k < s.size(); k++) {
		const uint8_t c = uint8_t(s[k]);
		if (c == 0xC3 && k + 1 < s.size()) r += kLatin[uint8_t(s[++k]) & 0x3F];
		else if (c < 0x80) r += std::isalnum(c) ? char(std::tolower(c)) : ' ';
		else if (c >= 0xC0) r += ' ';
	}
	return r;
}
/// Its words as the search knows them: "Steps" is "step".
std::vector<std::string> tokens(const std::string& s) {
	std::vector<std::string> v;
	for (std::string& w : cut(plain(s), ' ')) {
		if (w.empty()) continue;
		if (w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's') w.pop_back();
		v.push_back(w);
	}
	return v;
}

struct Gesture {
	std::string text, until;         // until: what is true once it is done; empty: a click on what is lit
	std::vector<std::string> words;  // what to light, the first that is there
};
struct Question {
	std::string ask, more;           // more: other words that find it
	std::vector<std::string> at;     // racine, seq, any, links...
	std::vector<Gesture> todo;
	bool first = false;
};
struct Line {  // a setting, a button, a page (no name); `machine` empty: of the window, `tab` its place
	std::string machine, tab, page, name, says, places;  // places: what a list can be
	std::vector<std::string> words;                      // of the window: what to light
};
struct Book {
	std::vector<Question> asks;
	std::vector<Line> lines;
	std::vector<std::vector<std::string>> same;       // words that mean the same
	std::map<std::string, std::string> title, intro;  // racine: RACINE, what it is
	std::map<std::string, std::string> hint;          // "racine LENGTH": the phrase of that button, whatever it says
	std::set<std::string> there;                      // "racine SEQ>GEN", "racine SEQ>GEN>Density"

	/// The {words; until what} at the end of a line, taken off it.
	static std::vector<std::string> aside(std::string& l, std::string& until) {
		std::vector<std::string> v;
		const size_t b = l.rfind('{');
		if (b == std::string::npos || l.back() != '}') return v;
		const std::vector<std::string> p = cut(l.substr(b + 1, l.size() - b - 2), ';');
		for (const std::string& w : cut(p[0], '|')) if (!w.empty()) v.push_back(w);
		if (p.size() > 1 && p[1].rfind("until ", 0) == 0) until = string::trim(p[1].substr(6));
		l = string::trim(l.substr(0, b));
		return v;
	}
	Book() {
		std::ifstream f(std::filesystem::u8path(asset::system("machines/res/guide/howto_en.md")));
		std::string at;
		for (std::string l; std::getline(f, l);) {
			l = string::trim(l);
			if (l.empty() || l.rfind("//", 0) == 0) continue;
			if (l.rfind("## ", 0) == 0) {
				Question q;
				q.first = l.rfind("## * ", 0) == 0;
				q.ask = l.substr(q.first ? 5 : 3), q.at = cut(at, ' ');
				asks.push_back(q);
			}
			else if (l.rfind("# ", 0) == 0) at = string::trim(l.substr(2));
			else if (at == "words") same.push_back(tokens(l));
			else if (at == "window") {
				Line w;
				std::string none;
				w.words = aside(l, none);
				const size_t g = l.find(" > "), c = g == std::string::npos ? g : l.find(": ", g);
				if (c == std::string::npos || l.rfind("- ", 0) != 0) continue;
				w.tab = l.substr(2, g - 2), w.name = l.substr(g + 3, c - g - 3), w.says = l.substr(c + 2);
				if (!w.says.empty()) w.says[0] = char(std::toupper(uint8_t(w.says[0])));
				if (w.words.empty()) w.words = {w.name};
				lines.push_back(w);
			}
			else if (asks.empty()) continue;
			else if (l[0] == '>') asks.back().more = string::trim(l.substr(1));
			else if (std::isdigit(uint8_t(l[0]))) {
				Gesture g;
				g.words = aside(l, g.until);
				g.text = string::trim(l.substr(std::min(l.find('.') + 1, l.size())));
				asks.back().todo.push_back(g);
			}
		}
		std::ifstream i(std::filesystem::u8path(asset::system("machines/res/guide/index.txt")));
		for (std::string l; std::getline(i, l);) {
			const std::vector<std::string> p = cut(l, '\t');
			if (p.size() < 5) continue;
			const std::string at = p[0] + " " + p[1] + ">" + p[2];
			if (!title.count(p[0])) title[p[0]] = p[3], intro[p[0]] = p[4];
			else if (p[1].empty()) hint[p[0] + " " + p[3]] = p[4];
			else there.insert(p[3].empty() ? at : at + ">" + p[3]);
			lines.push_back({p[0], p[1], p[2], p[3], p[4], p.size() > 5 ? p[5] : "", {}});
		}
		if (asks.empty() || title.empty()) WARN("Help: howto_en.md or index.txt is not in res/guide");
	}
	static bool window(const std::string& at) {  // a place that is not a machine like the others
		for (const char* w : {"", "arrangement", "links", "mixer", "session", "pushcore", "seve"}) if (at == w) return true;
		return false;
	}
	/// Asked at `at`, and what it speaks of is there.
	bool fits(const Question& q, const std::string& at) const {
		bool ok = false;
		for (const std::string& a : q.at) ok = ok || a == at || (!window(at) && (a == "any" || (a == "seq" && there.count(at + " SEQ>PLAY"))));
		if (!ok || window(at) || there.empty()) return ok;
		for (const Gesture& g : q.todo) {
			bool none = !g.words.empty();
			for (const std::string& w : g.words) if (path(w).empty() || there.count(at + " " + w)) none = false;
			if (none) return false;  // a page this machine has not
		}
		return true;
	}
	/// The questions of a place: its own, then the first ones, then the rest.
	std::vector<int> of(const std::string& at) const {
		std::vector<int> v;
		for (int turn = 0; turn < 3; turn++)
			for (int k = 0; k < int(asks.size()); k++) {
				const Question& q = asks[k];
				const bool own = std::find(q.at.begin(), q.at.end(), at) != q.at.end();
				if ((own ? 0 : q.first ? 1 : 2) == turn && fits(q, at)) v.push_back(k);
			}
		return v;
	}
};
const Book& book() {
	static const Book b;
	return b;
}

// -------------------------------------------------------------- the search

/// The letters to change, add, take away or exchange to go from one word to the other.
int typos(const std::string& a, const std::string& b) {
	std::vector<std::vector<int>> d(a.size() + 1, std::vector<int>(b.size() + 1, 0));
	for (size_t i = 0; i <= a.size(); i++)
		for (size_t j = 0; j <= b.size(); j++) {
			if (!i || !j) {
				d[i][j] = int(i + j);
				continue;
			}
			d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1] ? 1 : 0)});
			if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) d[i][j] = std::min(d[i][j], d[i - 2][j - 2] + 1);
		}
	return d[a.size()][b.size()];
}
/// How near the word typed is to a word of the help: 1 the same, 0 nothing in common.
float nearness(const std::string& t, const std::string& w) {
	if (t == w) return 1.f;
	if (t.size() > 1 && w.size() > t.size() && w.compare(0, t.size(), t) == 0) return 0.85f - 0.02f * std::min<int>(10, int(w.size() - t.size()));  // still typing
	const int far = t.size() < 4 ? 0 : t.size() < 7 ? 1 : 2;
	if (!far || std::abs(int(t.size()) - int(w.size())) > far) return 0.f;
	const int d = typos(t, w);
	return d > far ? 0.f : 0.65f - 0.1f * d;
}

struct Answer { int ask = -1, line = -1; float score = 0.f; };  // of the book
struct Search {
	std::vector<Answer> docs;
	std::map<std::string, std::vector<std::pair<int, float>>> at;  // a word: where it is, and what it weighs there
	void add(const std::string& s, float weight) {
		const int doc = int(docs.size()) - 1;
		for (const std::string& t : tokens(s)) {
			auto& v = at[t];
			if (!v.empty() && v.back().first == doc) v.back().second = std::max(v.back().second, weight);
			else v.push_back({doc, weight});
		}
	}
	Search() {
		const Book& b = book();
		for (int k = 0; k < int(b.asks.size()); k++) {
			docs.push_back({k, -1, 0.f});
			add(b.asks[k].ask, 10.f), add(b.asks[k].more, 8.f);
			for (const Gesture& g : b.asks[k].todo) add(g.text, 2.f);
		}
		for (int k = 0; k < int(b.lines.size()); k++) {
			const Line& l = b.lines[k];
			docs.push_back({-1, k, 0.f});
			add(l.name.empty() ? l.page : l.name, 10.f);
			if (!l.name.empty()) add(l.page, 5.f);
			add(l.tab, 4.f), add(l.places, 4.f);
			add(l.says, l.name.empty() ? 2.f : !l.tab.empty() && l.says.rfind(l.tab + ": ", 0) == 0 ? 1.f : 3.f);  // 1: what its whole tab is for
			if (const auto t = b.title.find(l.machine); t != b.title.end()) add(t->second, 5.f);
		}
	}
	/// What is typed, without its small words.
	static std::vector<std::string> heard(const std::string& asked) {
		static const std::set<std::string> kSmall = {"a", "an", "and", "are", "at", "be", "can", "do", "doe", "for", "from", "how", "i", "in", "is", "it", "make", "me", "my", "of", "on", "or", "the", "that", "thi", "this", "to", "what", "where", "which", "who", "with", "want", "you"};
		std::vector<std::string> q;
		for (const std::string& t : tokens(asked))
			if (!kSmall.count(t) && std::find(q.begin(), q.end(), t) == q.end()) q.push_back(t);
		return q;
	}
	static std::string joined(const std::vector<std::string>& v) {
		std::string s;
		for (const std::string& t : v) s += (s.empty() ? "" : " ") + t;
		return s;
	}
	/// The answers, the nearest first; `machine`: the one shown, `where`: the place, `in`: the machines of the session.
	std::vector<Answer> find(const std::string& asked, const std::string& machine, const std::string& where, const std::set<std::string>& in) const {
		const Book& b = book();
		const std::vector<std::string> q = heard(asked);
		const std::string whole = joined(q);
		std::vector<Answer> r;
		if (q.empty() || docs.empty()) return r;
		std::vector<float> score(docs.size(), 0.f);
		std::vector<int> hits(docs.size(), 0);
		for (const std::string& t : q) {
			std::map<std::string, float> close;
			for (const auto& w : at)
				if (const float k = nearness(t, w.first); k > 0.f) close[w.first] = k;
			for (const std::vector<std::string>& group : b.same) {
				bool one = false;
				for (const std::string& w : group) one = one || w == t || (t.size() > 3 && w.rfind(t, 0) == 0);
				if (one) for (const std::string& w : group) if (at.count(w)) close[w] = std::max(close[w], 0.7f);
			}
			std::vector<float> best(docs.size(), 0.f);
			for (const auto& c : close) {
				const std::vector<std::pair<int, float>>& v = at.find(c.first)->second;
				const float rare = std::log(1.f + float(docs.size()) / float(v.size()));
				for (const auto& d : v) best[d.first] = std::max(best[d.first], c.second * d.second * rare);
			}
			for (size_t d = 0; d < docs.size(); d++) if (best[d] > 0.f) score[d] += best[d], hits[d]++;
		}
		const int most = *std::max_element(hits.begin(), hits.end()), need = std::min(most, q.size() < 3 ? int(q.size()) : int(q.size()) - 1);
		if (!most) return r;
		const bool few = std::count_if(hits.begin(), hits.end(), [&](int h) { return h >= need; }) < 4;  // then those that miss a word come after
		std::vector<Answer> all;
		for (size_t d = 0; d < docs.size(); d++) {
			if (!hits[d] || hits[d] < need - (few ? 1 : 0)) continue;
			Answer a = docs[d];
			a.score = score[d] * hits[d] / float(q.size()) * (hits[d] < need ? 0.3f : 1.f);
			if (a.ask >= 0) {
				const Question& q = b.asks[a.ask];
				// The same question can have a different answer in the window
				// above a machine. Prefer that answer before removing duplicates.
				a.score *= b.fits(q, where) ? 1.6f : b.fits(q, machine) ? 1.4f : 1.2f;
			}
			else {
				const Line& l = b.lines[a.line];
				a.score *= l.machine.empty() ? 1.1f : l.machine == machine ? 1.25f : in.count(l.machine) ? 1.f : 0.6f;
				if (joined(heard(l.name.empty() ? l.page : l.name)) == whole) a.score *= 1.6f;
			}
			all.push_back(a);
		}
		std::stable_sort(all.begin(), all.end(), [](const Answer& x, const Answer& y) { return x.score > y.score; });
		std::set<std::string> had;
		std::map<std::string, int> named;
		for (const Answer& a : all) {
			if (a.ask >= 0 && !had.insert(b.asks[a.ask].ask).second) continue;  // asked at two places
			if (a.line >= 0) {  // the same setting on other machines: once; the same name: twice
				const Line& l = b.lines[a.line];
				const std::string n = l.name.empty() ? l.page : l.name;
				if (!had.insert(n + "|" + l.says).second || ++named[n] > 2) continue;
			}
			r.push_back(a);
			if (r.size() == 8) break;
		}
		return r;
	}
};

// ------------------------------------------------------------- the words lit

struct Target {
	Rect r;
	bool there = false, away = false;  // away: on another tab, the tab is lit
};
/// What the button of the scale says (Shell.cpp).
std::string keyNow() {
	if (!H().core) return "";
	const appcore::CoreParams c = appcore::coreParams();
	auto at = [](int p) { return int(H().core->m->params[p].getValue()); };
	return std::string(theory::noteName(at(c.root))) + " " + theory::mood(at(c.mood)).name;
}
/// A word of the questions as it is on the screen: "$" is the machine shown.
std::string told(const std::string& w) {
	if (w == "key") return keyNow();
	const size_t k = w.find('$');
	Item* i = k == std::string::npos ? nullptr : shown();
	return i ? w.substr(0, k) + i->name + w.substr(k + 1) : w;
}
/// "SEQ tab" is "SEQ" where the panel has no such tab.
std::string bare(const std::string& word) { return word.size() > 4 && !word.compare(word.size() - 4, 4, " tab") ? word.substr(0, word.size() - 4) : ""; }
/// Its panel is on the screen, no page over it.
bool panelSeen(Item* i) {
	if (!i || !i->mw || i == &H().seve) return false;
	for (widget::Widget* w = i->mw; w; w = w->parent) if (!w->visible) return false;
	return true;
}
/// Of what is shown under `w`, the first that says where `word` is hidden; `go`: it comes to the front.
bool hidden(widget::Widget* w, const std::string& word, Rect& r, bool go) {
	if (auto* s = dynamic_cast<appcore::Spots*>(w))
		if (s->elsewhere(word.c_str(), r, go)) return true;
	for (widget::Widget* c : w->children)
		if (c->visible && hidden(c, word, r, go)) return true;
	return false;
}
/// A tab of the deck: another button may have the same name.
bool deckTab(widget::Widget* w, const std::string& name, Rect& r) {
	if (auto* b = dynamic_cast<Btn*>(w)) return b->flat && b->label == name && appcore::Spots::place(b, b->box.zeroPos(), r);
	for (widget::Widget* c : w->children)
		if (c->visible && deckTab(c, name, r)) return true;
	return false;
}
/// One word, as it is.
Target look(const std::string& word) {
	Target t;
	Item* i = shown();
	if (word.empty()) return t;
	const bool panel = panelSeen(i);
	if (panel) {
		t.there = spot(word, t.r, 1, i->mw);
		if (t.there) return t;
		if (hidden(i->mw, word, t.r, false)) return t.there = t.away = true, t;
	}
	if (const std::string s = bare(word); !s.empty()) return look(s);
	t.there = spot(word, t.r) && !helpBox().contains(t.r.getCenter());  // the window's own buttons, and the page of the machine
	if (!t.there && !panel && hidden(APP->scene, word, t.r, false)) t.there = t.away = true;
	return t;
}
/// A word, a tab of the deck, a setting with its page: there, else its name, else its tab.
Target find(const std::string& given) {
	const std::string word = told(given);
	Target t;
	if (word.rfind("deck ", 0) == 0) return t.there = deckTab(APP->scene, word.substr(5), t.r), t;
	t = look(word);
	if (t.there) return t;
	if (const std::vector<std::string> p = path(word); !p.empty()) {
		if (p.size() > 2) t = look(p[2]);
		return t.there ? t : look(p[0] + " tab");
	}
	const auto h = book().hint.find(slugOf(shown()) + " " + word);
	return h == book().hint.end() ? t : look(h->second);
}
Target firstOf(const std::vector<std::string>& words) {
	Target far;
	for (const std::string& w : words) {
		const Target t = find(w);
		if (t.there && !t.away) return t;
		if (t.there && !far.there) far = t;
	}
	return far;
}
void bring(const std::string& given) {
	const std::string word = told(given);
	Item* i = shown();
	widget::Widget* from = panelSeen(i) ? static_cast<widget::Widget*>(i->mw) : APP->scene;
	Rect r;
	if (word.empty() || hidden(from, word, r, true)) return;
	if (const std::vector<std::string> p = path(word); !p.empty()) {
		if (p.size() > 2 && hidden(from, p[2], r, true)) return;
		if (!hidden(from, p[0] + " tab", r, true)) hidden(from, p[0], r, true);
	}
	else if (const std::string s = bare(word); !s.empty()) hidden(from, s, r, true);
}
std::string lit;  // the word under the mouse

/// SHOW ME: what is lit for a while, or until it is clicked.
struct Aim {
	std::vector<std::string> words;
	std::string say;     // under the answer: why it is not there
	double until = 0.0;  // 0: nothing
	int tries = 0;       // to bring it to the front, the machine may just have come
	Target at;
} aim;
/// The question open, and the gesture it waits for.
struct Doing {
	int ask = -1, step = 0;
	bool hit = false;    // pressed on what is lit
	Target at;
	bool going() const { return ask >= 0 && step < int(book().asks[ask].todo.size()); }
} doing;

bool menuOpen() {
	for (widget::Widget* c : APP->scene->children) if (dynamic_cast<ui::MenuOverlay*>(c) && !c->requestedDelete) return true;
	return false;
}
/// What a gesture waits for: a page of the deck, a machine, a state of the window.
bool holds(const std::string& until) {
	static const char* const kDeck[] = {"mixer", "sounds", "recording", "settings", "xl", "keyboard", "notes", "midi"};
	for (int k = 0; k < 8; k++) if (until == kDeck[k]) return deckPage() == k;
	if (until == "playing") return running();
	if (until == "rec") return H().rec && H().rec->state() != appeng::Recorder::IDLE;
	if (until == "keeping") return appeng::Arrangement::get().keeping();
	if (until == "arrangement") return arrangementOpen();
	if (until == "links") return linksOpen();
	if (until == "seve") return seveOpen();
	if (until == "finder") return finderOpen();
	return slugOf(shown()) == until;
}
/// Once a frame: where what the help speaks of is, and whether the gesture is done. True: laid again.
bool watch() {
	static bool was = false;
	static int turn = 0;
	const bool down = APP->window->win && glfwGetMouseButton(APP->window->win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
	const bool pressed = down && !was;
	const Vec mouse = APP->scene->mousePos;
	was = down;
	if (!helpOpen()) return false;
	const bool look_ = ++turn % 3 == 0;  // enough to follow a page that moves
	if (aim.until > 0.0) {
		if (system::getTime() > aim.until || (pressed && aim.at.there && !aim.at.away && aim.at.r.contains(mouse))) aim.until = 0.0, aim.at = Target();
		else if (look_) {
			aim.at = firstOf(aim.words);
			if (aim.tries > 0 && (!aim.at.there || aim.at.away) && --aim.tries % 4 == 0 && !aim.words.empty()) bring(aim.words[0]);
		}
	}
	if (!doing.going()) return false;
	const Gesture& g = book().asks[doing.ask].todo[doing.step];
	if (pressed && doing.at.there && !doing.at.away && doing.at.r.contains(mouse)) doing.hit = true;
	bool done = false;
	if (!g.until.empty()) done = holds(g.until);
	else if (doing.hit) done = !down && !menuOpen();
	else if (look_ && !g.words.empty() && path(g.words[0]).size() == 2) {  // "open that page": it is
		const Target t = look(g.words[0]);
		done = t.there && !t.away;
	}
	if (done) return doing.step++, doing.hit = false, doing.at = Target(), true;
	if (look_) doing.at = firstOf(g.words);
	return false;
}
void openAsk(int ask) { doing = Doing(), doing.ask = ask, aim = Aim(); }

Item* itemOf(const std::string& slug) {
	if (Item* i = shown(); i && slugOf(i) == slug) return i;
	for (Item& i : H().items) if (slugOf(&i) == slug) return &i;
	return slug == "seve" && H().seve.m ? &H().seve : nullptr;
}
void goTo(Item* i) {
	if (linksOpen()) links(false);
	if (arrangementOpen()) arrangement(false);
	if (i == &H().seve) return seve(true);
	if (seveOpen()) seve(false);
	if (current() != i->id) select(i->id);
}
/// Where one is: links, arrangement, mixer (PUSH CORE), else the machine shown.
std::string here() {
	if (linksOpen()) return "links";
	if (arrangementOpen()) return "arrangement";
	const std::string s = slugOf(shown());
	return s == "pushcore" ? "mixer" : s;
}
std::string titleOf(const std::string& at) {
	if (const auto t = book().title.find(at); t != book().title.end()) return t->second;
	if (at == "arrangement" || at == "links" || at == "mixer") return at[0] == 'a' ? "ARRANGEMENT" : at[0] == 'l' ? "LINKS" : "MIXER";
	Item* i = itemOf(at);  // not in the index
	return i ? i->name : at;
}
/// The place a question is asked at comes to the front. Empty: no machine of this session has it.
std::string goWhere(const Question& q) {
	const Book& b = book();
	if (const std::string at = here(); b.fits(q, at)) return at;
	const std::string& at = q.at[0];
	if (at == "arrangement") return arrangement(true), at;
	if (at == "links") return links(true), at;
	if (at == "mixer") return at;  // at the bottom, whatever is above
	if (Item* i = shown(); i && b.fits(q, slugOf(i))) return goTo(i), slugOf(i);
	for (Item& i : H().items) if (const std::string s = slugOf(&i); b.fits(q, s)) return goTo(&i), s;
	return "";
}
/// SHOW ME: its place opens, it is lit.
void point(const Line& l) {
	aim = Aim(), doing = Doing();
	aim.until = system::getTime() + 10.0, aim.tries = 24;
	if (l.machine.empty()) {
		static const std::map<std::string, int> kDeck = {{"MIXER", 0}, {"SOUNDS", 1}, {"RECORDING", 2}, {"SETTINGS", 3}, {"XL AND MACROS", 4}, {"KEYBOARD", 5}, {"NOTES", 6}, {"MIDI", 7}};
		if (const auto k = kDeck.find(l.tab); k != kDeck.end()) page(k->second);
		else if (l.tab == "ARRANGEMENT") arrangement(true);
		else if (l.tab == "LINKS") links(true);
		aim.words = l.words;
		if (l.words[0].rfind("strip ", 0) == 0) aim.say = "Beside the faders, once the name of a machine is clicked twice.";
		return;
	}
	Item* i = itemOf(l.machine);
	if (!i) {
		aim.words = {"+  Add a machine"};
		aim.say = titleOf(l.machine) + " is not in this session: add it, on the left.";
		return;
	}
	goTo(i);
	if (l.tab.empty()) aim.words = {l.name == titleOf(l.machine) ? i->name : l.name};
	else aim.words = {l.tab + ">" + l.page + (l.name.empty() ? "" : ">" + l.name)};
}

/// Over the whole window, takes nothing: the frame around what the help speaks of.
struct Light : widget::TransparentWidget {
	void draw(const DrawArgs& a) override {
		if (!helpOpen()) return;
		const Target t = !lit.empty() ? find(lit) : aim.until > 0.0 ? aim.at : doing.going() ? doing.at : Target();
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

/// A bold word of a card as the panel knows it, s[i, j): "SEQ tab".
std::string named(const std::string& s, size_t i, size_t j, bool tabs) {
	const bool tab = tabs || !s.compare(std::min(j + 2, s.size()), 4, " tab") || (i >= 9 && !s.compare(i - 9, 7, "onglet "));
	return s.substr(i, j - i) + (tab ? " tab" : "");
}
bool isTabs(const std::string& head) { return head == "The tabs" || head == "Les onglets"; }

/// What the help says, folded at the width, laid from the top to the bottom.
struct Page : widget::OpaqueWidget {
	struct Run { Rect r; std::string s; float size; bool bold; uint32_t color; int word; };
	struct Word { std::string s; int known = 0; };  // known: 1 no, 2 it is on the screen
	struct Tap {  // what a click does there
		enum Look { ROW, FOLDED, OPEN, BUTTON, CHIP } look;  // FOLDED, OPEN: a line that opens
		Rect r;
		Fn click;
		std::string label;
		bool on;
	};
	std::vector<Run> runs;
	std::vector<Word> words;
	std::vector<Btn*> own;
	std::vector<Tap> taps;
	NVGcolor hue;
	float y = 0.f, width = 0.f, margin = 14.f;  // margin: kept free on the right
	int hover = -1, over = -1, asked = 0;
	bool tabs = false, strong = false;  // tabs: under "The tabs"; strong: all of it bold
	static bool again;  // laid once more: a button came or went

	void clear(float w) {
		runs.clear(), words.clear(), taps.clear(), hover = over = -1, lit.clear();
		for (Btn* b : own) removeChild(b), delete b;
		own.clear();
		y = 10.f, width = w, margin = 14.f, tabs = strong = false;
	}
	/// `s` with its **bold** words from `x`, folded; `y` goes down.
	void say(const std::string& s, float x, float size, uint32_t color, float x0 = -1.f) {
		NVGcontext* vg = APP->window->vg;
		const float right = width - margin, high = std::round(size * 1.36f), space = textW(vg, " ", size) + 0.6f;
		float at = x0 >= 0.f ? x0 : x;
		bool bold = false, glue = true;
		for (size_t i = 0; i < s.size();) {
			size_t j = s.find("**", i);
			if (j == std::string::npos) j = s.size();
			const std::string part = s.substr(i, j - i);
			int w = -1;
			if (bold) w = int(words.size()), words.push_back({named(s, i, j, tabs)});
			const bool thick = bold || strong;
			for (size_t k = 0; k < part.size();) {
				if (part[k] == ' ') { glue = false, k++; continue; }
				size_t e = part.find(' ', k);
				if (e == std::string::npos) e = part.size();
				const std::string one = part.substr(k, e - k);
				const float len = textW(vg, one, size, thick);
				if (!glue && at > x) at += space;
				if (at + len > right && at > x && !glue) at = x, y += high;
				Run* last = runs.empty() ? nullptr : &runs.back();
				if (last && last->word == w && last->bold == thick && last->r.pos.y == y && !glue && at > x && last->size == size && last->color == color) {
					last->s += " " + one;  // one draw for the words that follow each other
					last->r.size.x = at + len - last->r.pos.x;
				}
				else runs.push_back({Rect(Vec(at, y), Vec(len, high)), one, size, thick, color, w});
				at += len, glue = true, k = e;
			}
			if (!part.empty() && part.back() == ' ') glue = false;
			bold = !bold, i = j + 2;
		}
		y += high;
	}
	void mark(const std::string& s, float x, float size, uint32_t color) {  // before a line, on it: a number, a point
		runs.push_back({Rect(Vec(x, y), Vec(0, std::round(size * 1.36f))), s, size, true, color, -1});
	}
	Btn* put(float x, float w, float h, std::string label, Fn f) {
		Btn* b = button(this, x, y, w, h, std::move(label), std::move(f));
		own.push_back(b);
		return b;
	}
	/// The whole line from `top` to `y`.
	void row(float top, Tap::Look look, Fn f) { taps.push_back({look, Rect(Vec(4, top), Vec(width - 8, y - top)), std::move(f), "", false}); }
	void tap(Rect r, const std::string& label, bool on, Tap::Look look, Fn f) { taps.push_back({look, r, std::move(f), label, on}); }
	void part(const Card& c, const Part& p) {
		switch (p.kind) {
			case Part::SAY: say(p.text, 14, 16.f, kText), y += 6; break;
			case Part::HEAD: tabs = isTabs(p.text), y += 12, say(p.text, 14, 13.f, kDim), y += 5; break;
			case Part::STEP: mark(string::f("%d", p.n), 14, 15.f, kAccent), say(p.text, 34, 15.f, kText), y += 6; break;
			case Part::POINT: mark("·", 16, 18.f, kAccent), say(p.text, 28, 15.f, kText), y += 4; break;
			case Part::EXAMPLE: example(c.examples[p.n]); break;
		}
	}
	/// Its title and its button; what to listen to once it plays.
	void example(const Example ex) {
		const bool plays = ex.plays(), now = plays && tried.title == ex.title;
		const float top = y;
		y += plays ? 3 : 0, strong = true, margin = plays ? 106.f : 14.f;
		say(ex.title, 14, 15.f, kText), strong = false, margin = 14.f;
		if (plays) {
			Btn* b = put(width - 98, 84, 26, fr() ? "Essayer" : "Try it", [ex] { tryIt(ex), again = true; });
			b->box.pos.y = top, b->tint = hex(kGreen), b->bold = true;
			b->tip = ex.asks[0] == "resamp" ? "It records the other machines into an empty slot, then plays them: nothing of yours is written over" : "It plays now, in an empty scene: nothing of yours is written over";
			y = std::max(y, top + 26.f);
		}
		y += 4;
		if (now && !tried.said.empty()) say(tried.said, 14, 14.f, tried.bad ? kRed : kGreen), y += 2;
		if (now || !plays)
			for (const auto& [who, what] : ex.says) {
				float x = 14;
				if (!who.empty()) mark(who, 14, 14.f, kAccent), x = 14 + textW(APP->window->vg, who, 14.f, true) + 8;
				say(what, 14, 15.f, kText, x);
				y += 3;
			}
		if (now && tried.how != Tried::NONE) y += 2, put(14, width - 28, 28, fr() ? "Remettre ce que j'avais" : "Put back what I had", [] { putBack(), again = true; }), y += 30;
		y += now || !plays ? 10 : 4;
	}
	int wordAt(Vec p) const {
		for (const Run& r : runs)
			if (r.word >= 0 && r.r.contains(p)) return r.word;
		return -1;
	}
	int tapAt(Vec p) const {
		for (int k = int(taps.size()) - 1; k >= 0; k--)
			if (taps[k].r.contains(p)) return k;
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
		const bool mine = e.getTarget() == this;
		hover = mine ? wordAt(e.pos) : -1, over = mine ? tapAt(e.pos) : -1;
		lit = hover >= 0 ? words[hover].s : "";
		if ((hover >= 0 && words[hover].known == 2) || over >= 0) cursor(3);
	}
	void onLeave(const LeaveEvent& e) override { hover = over = -1, lit.clear(); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT || e.getTarget() != this) return;
		if (const int w = wordAt(e.pos); w >= 0) return bring(words[w].s);
		if (const int k = tapAt(e.pos); k >= 0) {
			const Fn f = taps[k].click;  // it may lay the page again
			f(), again = true;
		}
	}
	void draw(const DrawArgs& a) override {
		NVGcontext* vg = a.vg;
		for (int k = 0; k < int(taps.size()); k++) {
			const Tap& t = taps[k];
			const bool under = k == over;
			if (t.look >= Tap::BUTTON) {
				kit::box(vg, t.r, t.on ? hex(kAccent) : hex(under ? kHover : kRaised), 5.f);
				text(vg, t.r.getCenter().x, t.r.getCenter().y + 0.5f, t.label, t.look == Tap::CHIP ? 12.f : 13.f, hex(t.on ? kGround : kText), NVG_ALIGN_CENTER, true, t.r.size.x - 6.f);
				continue;
			}
			if (under) kit::box(vg, t.r, hex(kRaised), 5.f);
			if (t.look == Tap::ROW) continue;
			const float x = 16.f, y = t.look == Tap::OPEN ? t.r.pos.y + 15.f : t.r.pos.y + std::min(15.f, t.r.size.y / 2);
			nvgBeginPath(vg);
			if (t.look == Tap::OPEN) nvgMoveTo(vg, x - 4, y - 2), nvgLineTo(vg, x + 4, y - 2), nvgLineTo(vg, x, y + 3);
			else nvgMoveTo(vg, x - 2, y - 4), nvgLineTo(vg, x + 3, y), nvgLineTo(vg, x - 2, y + 4);
			nvgClosePath(vg);
			nvgFillColor(vg, hex(t.look == Tap::OPEN ? kAccent : kDim));
			nvgFill(vg);
		}
		for (const Run& r : runs) {
			const bool on = r.word >= 0 && r.word == hover, known = r.word >= 0 && words[r.word].known == 2;
			text(vg, r.r.pos.x, r.r.pos.y + r.r.size.y / 2, r.s, r.size, known ? (on ? hex(kText) : hue) : hex(r.color), NVG_ALIGN_LEFT, r.bold);
			if (known) kit::box(vg, Rect(Vec(r.r.pos.x, r.r.getBottom() - 2), Vec(r.r.size.x, 1)), alpha(hue, on ? 1.f : 0.4f), 0.f);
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
	static constexpr float kTopRoom = 78.f;  // the name, the search
	static constexpr size_t kAsks = 10;      // shown at first
	ui::ScrollWidget* scroll;
	Page* page;
	Edge* edge;
	Btn *shut, *tongue, *wipe;
	Field* field;
	Card card;
	std::string slug = "-", was, chosen;  // was: the place the last time; chosen: the one clicked, "" = where one is
	std::string typed, asked;             // the search as it is written; asked: "" while it says nothing yet
	std::vector<Answer> answers;
	int answered = -1;             // the answer shown last, for what it says
	bool french = false, found = false, all = false, reveal = false;
	float askAt = 0.f;             // where the question open is; reveal: brought in sight
	std::set<std::string> opened;  // the titles of the card
	float w = 0.f;
	Help() {
		scroll = new ui::ScrollWidget, addChild(scroll);
		page = new Page, scroll->container->addChild(page);
		scroll->hideScrollbars = false;
		shut = button(this, 0, 6, 28, 28, "×", [] { help(false); });
		shut->tip = "Close (H)", shut->size = 20.f;
		tongue = button(this, 0, 6, 34, 28, "", [] { H().helpFrench = !H().helpFrench; });
		tongue->dynamic = [] { return std::string(fr() ? "EN" : "FR"); };
		tongue->tip = "The page of the machine in the other language: English, French";
		field = put(this, new Field, 10, 42, 100, 30);
		field->placeholder = "Search: velocity, mute, scale...";
		field->enter = [this] { answer(0); };
		wipe = button(this, 0, 45, 24, 24, "×", [this] { field->setText(""); });
		wipe->tip = "Back to the questions", wipe->flat = true, wipe->size = 17.f;
		edge = new Edge, addChild(edge);
	}
	std::string place() const { return chosen.empty() ? here() : chosen; }
	/// Its machine's page is under the questions.
	bool withCard() const {
		const std::string at = place();
		return !linksOpen() && !arrangementOpen() ? at.empty() || at == slug || (slug == "pushcore" && at == "mixer") : at == slug;
	}
	void answer(int k) {
		if (k < 0 || k >= int(answers.size())) return;
		APP->event->setSelectedWidget(nullptr);  // the letters play again
		const Answer a = answers[k];
		answered = k, Page::again = true;
		if (a.line >= 0) return point(book().lines[a.line]);
		if (open(a.ask)) field->setText(""), reveal = true;
	}
	/// A question, where it is asked. False: nothing here has it.
	bool open(int ask) {
		const Question& q = book().asks[ask];
		const std::string at = goWhere(q);
		if (at.empty()) return H().notice("No machine of this session has it", true), false;
		openAsk(ask), chosen = at == here() ? "" : at;
		return true;
	}

	// --- laid, from the top to the bottom

	void head(const std::string& s) { page->strong = true, page->say(s, 14, 17.f, kText), page->strong = false, page->y += 4; }
	void chips(const std::string& at) {
		std::vector<std::string> v;
		for (const std::string& k : {slug, at}) if (!Book::window(k) && std::find(v.begin(), v.end(), k) == v.end()) v.push_back(k);
		for (const char* k : {"session", "arrangement", "mixer", "links"}) v.push_back(k);
		float x = 12.f;
		for (const std::string& k : v) {
			const std::string s = titleOf(k);
			const float wide = std::min(textW(APP->window->vg, s, 12.f, true) + 16.f, page->width - 24.f);
			if (x > 12.f && x + wide > page->width - 8.f) x = 12.f, page->y += 28.f;
			page->tap(Rect(Vec(x, page->y), Vec(wide, 24)), s, k == at, Page::Tap::CHIP, [this, k] { chosen = k == here() ? "" : k, doing = Doing(), all = false; });
			x += wide + 5.f;
		}
		page->y += 36.f;
	}
	void question(int k) {
		const Question& q = book().asks[k];
		const bool open_ = doing.ask == k;
		std::string s = q.ask;
		if (s.rfind("How do I ", 0) == 0 && s.size() > 9) s = s.substr(9), s[0] = char(std::toupper(uint8_t(s[0])));
		float top = page->y;
		if (open_) askAt = top;
		page->y += 4, page->say(s, 28, 15.f, open_ ? kAccent : kText), page->y += 4;
		page->row(top, open_ ? Page::Tap::OPEN : Page::Tap::FOLDED, [this, k] { doing.ask == k ? void(doing = Doing()) : void(open(k)); });
		if (!open_) return;
		page->y += 2;
		for (int n = 0; n < int(q.todo.size()); n++) {
			const bool now = n == doing.step, past = n < doing.step;
			top = page->y;
			page->y += 3, page->mark(string::f("%d", n + 1), 28, 15.f, past ? kGreen : now ? kAccent : kFaint);
			page->say(q.todo[n].text, 46, 15.f, past ? kFaint : now ? kText : kDim), page->y += 3;
			page->row(top, Page::Tap::ROW, [n] { doing.step = n, doing.hit = false, doing.at = Target(); });
			if (!now) continue;
			page->tap(Rect(Vec(46, page->y), Vec(66, 24)), n + 1 < int(q.todo.size()) ? "NEXT" : "DONE", false, Page::Tap::BUTTON, [] { doing.step++, doing.hit = false, doing.at = Target(); });
			page->y += 30.f;
		}
		page->y += 8.f;
	}
	void questions(const std::string& at) {
		const std::vector<int> v = book().of(at);
		if (v.empty()) return;
		head("How do I...");
		const bool more = v.size() > kAsks + 1 && !all && std::find(v.begin() + kAsks, v.end(), doing.ask) == v.end();
		for (size_t k = 0; k < (more ? kAsks : v.size()); k++) question(v[k]);
		if (more) {
			const float top = page->y;
			page->y += 4, page->say(string::f("%d more questions", int(v.size() - kAsks)), 28, 15.f, kDim), page->y += 4;
			page->row(top, Page::Tap::FOLDED, [this] { all = true; });
		}
		page->y += 14.f;
	}
	void theCard() {
		const std::vector<Part>& v = card.parts;
		size_t k = 0;
		for (; k < v.size() && v[k].kind != Part::HEAD; k++) page->part(card, v[k]);  // what it is
		struct Section { size_t from, to; bool tries; };
		std::vector<Section> s;
		for (; k < v.size(); k++) {
			if (v[k].kind == Part::HEAD) s.push_back({k, k, false});
			s.back().to = k + 1, s.back().tries = s.back().tries || v[k].kind == Part::EXAMPLE;
		}
		for (const Section& q : s) if (q.tries) for (size_t n = q.from; n < q.to; n++) page->part(card, v[n]);  // the examples, then the rest folded
		page->y += 8.f;
		for (const Section& q : s) {
			if (q.tries) continue;
			const std::string title = v[q.from].text;
			const bool on = opened.count(title);
			const float top = page->y;
			page->y += 4, page->strong = true, page->say(title, 28, 15.f, kText), page->strong = false, page->y += 4;
			page->row(top, on ? Page::Tap::OPEN : Page::Tap::FOLDED, [this, title] { if (!opened.insert(title).second) opened.erase(title); });
			if (!on) continue;
			page->y += 4, page->tabs = isTabs(title);
			for (size_t n = q.from + 1; n < q.to; n++) page->part(card, v[n]);
			page->y += 8;
		}
		const float top = page->y;
		page->y += 4, page->say(fr() ? "Le guide entier, dans le navigateur" : "The whole guide, in your browser", 28, 14.f, kDim), page->y += 4;
		page->row(top, Page::Tap::ROW, [this] { openGuide(slug); });
	}
	void results() {
		if (answers.empty()) return page->say("Nothing has that name. One word is enough: mute, scale, velocity.", 14, 15.f, kDim);
		const Book& b = book();
		for (int k = 0; k < int(answers.size()); k++) {
			const Answer& a = answers[k];
			std::string name, where, says;
			if (a.ask >= 0) {
				const Question& q = b.asks[a.ask];
				name = q.ask, says = q.todo.empty() ? "" : q.todo[0].text;
				where = q.at[0] == "any" || q.at[0] == "seq" ? "Step by step" : "Step by step, " + titleOf(q.at[0]);
			}
			else {
				const Line& l = b.lines[a.line];
				name = l.name.empty() ? l.page : l.name, says = l.says;
				if (l.machine.empty()) where = l.tab == "TOP" ? "At the top" : l.tab == "LEFT" ? "On the left" : l.tab == "ARRANGEMENT" ? l.tab : l.tab + ", at the bottom";
				else {
					where = titleOf(l.machine) + (l.tab.empty() ? "" : " > " + l.tab) + (l.name.empty() || l.page.empty() || l.page == l.tab ? "" : " > " + l.page);
					if (!itemOf(l.machine)) where += "  (not in this session)";
				}
			}
			const float top = page->y;
			page->y += 1, page->strong = true, page->margin = 104.f, page->say(name, 14, 16.f, kText), page->strong = false, page->margin = 14.f;
			page->tap(Rect(Vec(page->width - 92, top), Vec(78, 25)), "SHOW ME", answered == k && aim.until > 0.0, Page::Tap::BUTTON, [this, k] { answer(k); });
			page->y = std::max(page->y, top + 27.f);
			page->say(where, 14, 13.f, kAccent), page->y += 2;
			if (!says.empty()) page->say(says, 14, 15.f, kText);
			if (answered == k && !aim.say.empty()) page->say(aim.say, 14, 14.f, kGreen);
			page->y += 16.f;
		}
	}
	void lay() {
		page->clear(scroll->box.size.x - 12);
		if (!asked.empty()) results();
		else {
			const std::string at = place();
			chips(at), questions(at);
			if (withCard()) theCard();
		}
		page->box.size = Vec(page->width, page->y + 14);
	}
	void step() override {
		Item* i = shown();
		const std::string s = slugOf(i);
		if (s != slug || french != fr()) {
			if (s != slug) tried = Tried(), opened.clear();
			slug = s, french = fr();
			found = !s.empty() && card.read(asset::system("guide/" + std::string(french ? "cards_fr/" : "cards_en/") + s + ".md"));
			if (!found && french) found = !s.empty() && card.read(asset::system("guide/cards_en/" + s + ".md"));
			if (!found) {
				card = Card();
				const auto says = book().intro.find(s);
				card.parts.push_back({Part::SAY, !i ? "Choose a machine on the left: its help is here." : says != book().intro.end() && !says->second.empty() ? says->second : i->name + " has no page here."});
			}
			if (asked.empty() && !doing.going()) scroll->offset = Vec();
			lit.clear(), Page::again = true;
			page->hue = i ? i->color : hex(kAccent);
		}
		follow();
		if (const std::string at = here(); at != was) {  // elsewhere: its questions, unless one is open that leads there
			const bool going = doing.going(), same = going && book().fits(book().asks[doing.ask], at);
			chosen = same || !going ? "" : chosen.empty() ? was : chosen;
			if (!going) doing = Doing();
			was = at, all = false, Page::again = true;
			if (!field->text.empty()) typed.clear();
		}
		if (field->text != typed) {
			typed = field->text, asked = Search::heard(typed).empty() ? "" : typed;
			if (!asked.empty()) {
				std::set<std::string> in;
				for (Item& m : H().items) in.insert(slugOf(&m));
				static const Search search;  // made at the first one
				answers = search.find(asked, s, here(), in);
			}
			answered = -1, aim = Aim(), scroll->offset = Vec(), Page::again = true;
		}
		static std::string said;  // an answer came: said under the example
		if (said != tried.said) said = tried.said, Page::again = true;
		static bool aiming = false;
		if (aiming != (aim.until > 0.0)) aiming = !aiming, Page::again = true;
		if (watch()) Page::again = true;
		scroll->box = Rect(Vec(2, kTopRoom), Vec(box.size.x - 2, std::max(0.f, box.size.y - kTopRoom)));
		if (Page::again || w != box.size.x) Page::again = false, w = box.size.x, lay();
		if (reveal && asked.empty()) reveal = false, scroll->offset = Vec(0, std::max(0.f, askAt - 8.f));
		shut->box.pos.x = box.size.x - 36, tongue->box.pos.x = box.size.x - 74;
		field->box.size.x = box.size.x - 20;
		wipe->visible = !field->text.empty(), wipe->box.pos.x = box.size.x - 37;
		edge->box = Rect(Vec(), Vec(6, box.size.y));
		OpaqueWidget::step();
	}
	void draw(const DrawArgs& a) override {
		kit::box(a.vg, box.zeroPos(), hex(kPanel), 0.f);
		Item* i = shown();
		const bool its = i && (withCard() || !asked.empty());
		text(a.vg, 16, 21, its ? i->name : i || !place().empty() ? titleOf(place()) : "Help", 19.f, its ? i->color : hex(kText), NVG_ALIGN_LEFT, true, box.size.x - 100);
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
	if (on) return;
	lit.clear(), aim = Aim();
	if (pane && APP->event->getSelectedWidget() == pane->field) APP->event->setSelectedWidget(nullptr);  // the letters play again
}
std::string helpWords() {
	std::string s;
	if (!pane) return s;
	auto look = [&](const std::string& t, bool tabs) {
		bool bold = false;
		for (size_t i = 0; i < t.size();) {
			size_t j = t.find("**", i);
			if (j == std::string::npos) j = t.size();
			if (bold)
				if (const std::string w = named(t, i, j, tabs); !find(w).there) s += (s.empty() ? "" : ", ") + w;
			bold = !bold, i = j + 2;
		}
	};
	bool tabs = false;
	for (const Part& p : pane->card.parts) {
		if (p.kind == Part::HEAD) tabs = isTabs(p.text);
		if (p.kind != Part::EXAMPLE) look(p.text, tabs);
		else for (const auto& [who, what] : pane->card.examples[p.n].says) look(what, tabs);
	}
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
