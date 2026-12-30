// The page of CONFLUENCE, in place of its panel: the pictures of the pieces running one over the
// other, two or four decks, their mixer with the strip of the session, and the music files. The
// library lives here (one for the application): what it gives goes to the decks by
// confluence::Seat, what the hand does on them comes back to it (cues, grids, what was played).
#include "Shell.hpp"
#include "Zones.hpp"
#include "../host/Dj.hpp"
#include "../host/Host.hpp"
#include "../engine/AppEngine.hpp"
#include "../../src/facades/InsertMenu.hpp"
#include "../../src/machines/confluence/Library.hpp"
#include "../../src/machines/confluence/Seat.hpp"
#include "../../src/machines/confluence/StemsBench.hpp"
#include "../../src/machines/confluence/NotesClip.hpp"
#include "../../src/core/Instrument.hpp"
#include <osdialog.h>
#include <future>

extern "C" {  // stb_image, compiled once by nanovg
unsigned char* stbi_load_from_memory(unsigned char const* buffer, int len, int* x, int* y, int* comp, int req_comp);
int stbi_info_from_memory(unsigned char const* buffer, int len, int* x, int* y, int* comp);
void stbi_image_free(void* retval_from_stbi_load);
}

using namespace rack;
using namespace kit;
using namespace confluence;
using host::Item;

namespace shell {
static host::Host& H() { return host::get(); }
static Seat* seatOf(int64_t id) { Item* i = H().find(id); return i ? dynamic_cast<Seat*>(i->m) : nullptr; }
static const NVGcolor kHue[kDecks] = {hex(0x60D0E0), hex(0xE8B050), hex(0x70D890), hex(0xE070C0)};
static const char* const kLetter[kDecks] = {"A", "B", "C", "D"};
static const NVGcolor kCueHue[8] = {hex(0x6CD66C), hex(0x5AB8F0), hex(0xB58CF0), hex(0xF08CC0), hex(0xF0D850), hex(0xF06A50), hex(0x50D8C8), hex(0xB8E050)};

// ------------------------------------------------------------------ the library and the decks' files

static std::unique_ptr<Library> lib_;
static Library& lib() {
	if (!lib_) lib_ = std::make_unique<Library>(), lib_->open(asset::user("Confluence"));
	return *lib_;
}
/// The parts of the pieces: voice, drums, bass, the rest (StemsBench.hpp).
static std::unique_ptr<StemsBench> bench_;
static StemsBench& bench() {
	if (!bench_) bench_ = std::make_unique<StemsBench>(asset::user("Confluence"));
	return *bench_;
}
static const char* const kPart[kStemParts] = {"VOICE", "DRUMS", "BASS", "REST"};
static const NVGcolor kPartHue[kStemParts] = {hex(0xF08CC0), hex(0xF0D850), hex(0x5AB8F0), hex(0x8CD870)};
static std::set<uint64_t> wanted_;  // to be taken apart once the model is there
typedef std::shared_ptr<const std::vector<uint8_t>> Art;  // kArt x kArt, RGBA
static constexpr int kArt = 80;
/// The cover in the file, small and square. A thread's: a big one takes a tenth of a second.
static Art artOf(const std::string& path) {
	const std::vector<uint8_t> f = readCover(path);
	int w = 0, h = 0, n = 0;
	if (f.empty() || !stbi_info_from_memory(f.data(), int(f.size()), &w, &h, &n) || w < 8 || h < 8 || double(w) * h > 4e7) return nullptr;
	const std::unique_ptr<unsigned char, void (*)(void*)> px(stbi_load_from_memory(f.data(), int(f.size()), &w, &h, &n, 4), stbi_image_free);
	if (!px) return nullptr;
	auto out = std::make_shared<std::vector<uint8_t>>(size_t(kArt) * kArt * 4);
	const int side = std::min(w, h), x0 = (w - side) / 2, y0 = (h - side) / 2;
	for (int y = 0; y < kArt; y++)
		for (int x = 0; x < kArt; x++) {  // the mean of what each point covers
			const int l = x0 + int(int64_t(x) * side / kArt), r = std::max(l + 1, x0 + int(int64_t(x + 1) * side / kArt)), t = y0 + int(int64_t(y) * side / kArt), b = std::max(t + 1, y0 + int(int64_t(y + 1) * side / kArt));
			uint64_t sum[4] = {};
			for (int j = t; j < b; j++)
				for (int i = l; i < r; i++)
					for (int c = 0; c < 4; c++) sum[c] += px.get()[(size_t(j) * w + i) * 4 + c];
			for (int c = 0; c < 4; c++) (*out)[(size_t(y) * kArt + x) * 4 + c] = uint8_t(sum[c] / (uint64_t(r - l) * (b - t)));
		}
	return out;
}
struct Ready { std::unique_ptr<Prepared> piece; Art art; };
struct Loading { int64_t module; int deck; uint32_t turn; double at; std::shared_ptr<const Track> track; std::future<Ready> ready; };
static std::vector<Loading> loading_;
/// The parts of a piece already on its deck, being read. `gone`: they are wrong, or of another file: thrown away.
struct Parting {
	struct Got { std::shared_ptr<const Stems> stems; std::string why; bool gone = false; };
	int64_t module; int deck; uint64_t id; std::shared_ptr<const Track> track; std::shared_ptr<const std::vector<int64_t>> onset; std::future<Got> ready;
	std::shared_ptr<std::atomic<bool>> stop = std::make_shared<std::atomic<bool>>(false);
};
static std::vector<Parting> parting_;
static const char* const kFull = "Too big for the memory left";
/// `f` on a thread of its own. Not valid(): the system gives none.
template <class F> static auto later(F f) -> std::future<decltype(f())> {
	try { return std::async(std::launch::async, std::move(f)); }
	catch (std::exception&) { return {}; }
}
/// What is on a deck, for the page: the piece, its picture, where it is now.
struct Shown {
	std::shared_ptr<const Track> track;
	std::shared_ptr<const std::vector<int64_t>> onset;
	bool parts = false;     // read, or being read
	bool missed = false;    // they could not be: a click tries again
	double given = 0.0;     // when the deck was given its piece
	std::vector<int> tile;  // of the picture that runs, made when first seen
	int whole = -1;         // the small one
	Art art;                // the cover, and its picture once seen
	int cover = -1;
	double pos = 0.0, seenAt = 0.0, seekAt = -1.0, heard = 0.0;
	int seekWait = 0;
	bool counted = false;
	DeckView previous;  // the last edits from this deck, not those from another copy of the piece
	void clear() {
		NVGcontext* vg = APP->window->vg;
		for (int i : tile) if (i > 0) nvgDeleteImage(vg, i);
		if (whole > 0) nvgDeleteImage(vg, whole);
		if (cover > 0) nvgDeleteImage(vg, cover);
		tile.clear(), whole = cover = -1, track = nullptr, art = nullptr, onset = nullptr, parts = missed = false;
	}
};
struct Four { Shown d[kDecks]; };
static std::map<int64_t, Four> four_;

static void say(const std::string& s, bool bad = false) { H().notice(s, bad); }

/// What was to come on this deck does not: its name goes back to the piece it holds. `keep`: with
/// none, the session does not forget the file it asked for (a disk not plugged in).
static void backTo(int64_t module, int d, bool keep) {
	Seat* s = seatOf(module);
	if (!s) return;
	Seat::Piece& p = s->piece[d];
	const Shown& w = four_[module].d[d];
	p.id = s->table.look().deck[d].id, p.wait = false;
	const Facts* f = p.id ? lib().get(p.id) : nullptr;
	if (p.id && !f && w.track && w.track->facts.id == p.id) f = &w.track->facts;
	if (f) p.path = f->path;
	else if (!keep) p.path.clear();
	s->setTitle(d, f ? f->shown() : "");
}
/// Nothing on this deck any more, nor coming.
static void bare(Seat& s, int64_t module, int d) {
	const uint32_t turn = s.piece[d].turn + 1;
	s.piece[d] = Seat::Piece(), s.piece[d].turn = turn, s.setTitle(d, "");
	four_[module].d[d].clear();
}
/// `at`: where it starts, seconds; under 0: at its first sound.
static void put(int64_t module, int d, uint64_t id, double at = -1.0) {
	Seat* s = seatOf(module);
	const Facts* f = id ? lib().get(id) : nullptr;
	if (!s || !f) return;
	Seat::Piece& p = s->piece[d];
	if (const DeckView k = s->table.look().deck[d]; k.playing) {
		if (!p.wait && p.id != k.id) backTo(module, d, false);  // a session, or its Undo, had named another one
		return say(string::f("Deck %s is playing: stop it first", kLetter[d]), true);
	}
	p.id = id, p.path = f->path, p.at = std::max(0.0, at), p.want = false, p.wait = true;
	const uint32_t turn = ++p.turn;
	s->setTitle(d, f->shown());
	lib().load(id, APP->engine->getSampleRate(), [=](std::shared_ptr<const Track> t, const std::string& why) {
		Seat* s = seatOf(module);
		if (!s || s->piece[d].turn != turn) return;
		if (!t) {
			backTo(module, d, at >= 0.0);
			return say(why.empty() ? "This file cannot be read" : why, true);
		}
		Loading l{module, d, turn, at, t, {}};
		l.ready = later([t] { return Ready{prepare(t), artOf(t->facts.path)}; });  // where it strikes: a tenth of a second for a long piece
		if (!l.ready.valid()) return backTo(module, d, at >= 0.0), say(kFull, true);
		loading_.push_back(std::move(l));
	});
}
static void shelf(Seat& s, const View& v) {
	Search q;
	q.sorted = true, q.sort = Sort::MATCH;
	int lead = v.leader;
	for (int d = 0; d < kDecks && lead < 0; d++) if (v.deck[d].playing) lead = d;
	if (v.alive) q.bpm = float(v.bpm);
	if (lead >= 0) if (const Facts* f = lib().get(s.piece[lead].id)) q.key = f->key, q.energy = f->energy;
	auto out = std::make_unique<Shelf>();
	for (uint64_t id : lib().search(q)) {
		const Facts* f = lib().get(id);
		if (!f || f->missing) continue;
		Shelf::Row r;
		r.id = id;
		std::string plain;  // the Push has no accents
		for (size_t i = 0; i < f->shown().size(); i++) {
			const uint8_t c = uint8_t(f->shown()[i]);
			if (c < 0x80) plain += char(c);
			else if (c >= 0xC0) plain += '?';
		}
		std::snprintf(r.line, sizeof(r.line), "%6.2f %-3s %.56s", f->grid.bpm, wheelName(f->key).c_str(), plain.c_str());
		out->row.push_back(r);
		if (out->row.size() >= 400) break;
	}
	s.setShelf(std::move(out));
}

/// The first deck that does not play, the empty ones before.
static int freeDeck(Seat& s, int decks) {
	const View v = s.table.look();
	for (int pass = 0; pass < 2; pass++)
		for (int d = 0; d < decks; d++)
			if (!v.deck[d].playing && !s.piece[d].wait && (pass || !v.deck[d].loaded)) return d;
	return -1;
}
static uint64_t chosen_ = 0;  // in the list of the page
static bool paused_ = false;  // the files wait to be listened to: asked by the hand
static bool heavy_ = false;   // or because the sound needs the processor
static void walk(int lines);  // the choice goes down the list
static void listTaken();

/// A deck of `id` on another one: the page knows it too.
static void twin(int64_t module, int from, int to) {
	Seat* s = seatOf(module);
	if (!s || s->table.look().deck[to].playing || !s->piece[from].id) return;
	const DeckView k = s->table.look().deck[from];
	Shown &a = four_[module].d[from], &b = four_[module].d[to];
	if (!a.track || a.track->facts.id != k.id) return;  // it is changing
	b.clear(), b.track = a.track, b.art = a.art, b.counted = true, b.onset = a.onset, b.parts = a.parts && k.apart, b.given = system::getTime();
	const Facts* f = lib().get(k.id);
	Seat::Piece& p = s->piece[to];
	p.id = k.id, p.path = f ? f->path : a.track->facts.path, p.want = p.wait = false, p.turn++;  // the one it holds, not one that comes
	s->setTitle(to, f ? f->shown() : a.track->facts.shown());
	s->ask(A_DOUBLE, to, 0.0, from);
}

// ------------------------------------------------------------------ the parts

/// The parts of what is on this deck, from the disk, while it plays or not.
static void bring(int64_t module, int d, uint64_t id) {
	Shown& w = four_[module].d[d];
	const Facts* f = lib().get(id);
	if (!f || !w.track || !w.onset) return;
	w.parts = true;
	Parting p{module, d, id, w.track, w.onset, {}};
	p.ready = later([t = w.track, path = bench().file(id), music = f->path, stop = p.stop] {
		Parting::Got g;
		const stems::Fit fit = stems::fits(path, music, g.why);
		g.gone = fit == stems::Fit::CHANGED;
		if (fit != stems::Fit::GOOD) return g;
		auto s = std::make_shared<Stems>();
		if (stems::read(path, *t, *s, g.why, stop.get(), &g.gone)) g.stems = std::move(s);
		return g;
	});
	if (!p.ready.valid()) return w.missed = true, say(kFull, true);
	parting_.push_back(std::move(p));
}
static std::string named(uint64_t id) { const Facts* f = lib().get(id); return f ? f->shown() : "This piece"; }
/// Asked by the hand: taken apart now if the model is there, else when it comes.
static void takeApart(uint64_t id, bool first) {
	const Facts* f = lib().get(id);
	if (!f || !f->bad.empty() || f->missing) return say("This file cannot be read", true);
	if (bench().model() == StemsBench::THERE) return bench().take(*f, first);
	wanted_.insert(id);
}
static void modelMenu(ui::Menu* g, uint64_t piece) {
	const StemsBench::Model m = bench().model();
	if (m == StemsBench::COMING) return g->addChild(createMenuItem("Stop: the model is not wanted", "", [] { bench().stopModel(), wanted_.clear(); }));
	if (m != StemsBench::NONE) return;
	g->addChild(createMenuLabel("Voice, drums, bass and the rest, each on its own"));
	g->addChild(createMenuLabel("It takes a model made by Deezer: Spleeter, 4 stems"));
	g->addChild(createMenuItem("Get it from Deezer (github.com, once)", "146 MB", [=] { if (piece) wanted_.insert(piece); bench().getModel(); }));
	g->addChild(createMenuItem("I have the file 4stems.tar.gz", "", [=] {
		char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, nullptr);
		if (!p) return;
		if (piece) wanted_.insert(piece);
		bench().useModel(p), std::free(p);
	}));
}

// ------------------------------------------------------------------ the notes

/// What is done with the notes of a piece once they are there, by the number of their job; false: not yet, at the next frame.
struct After { uint64_t id = 0; std::function<bool()> then; };
static std::map<uint32_t, After> after_;
static std::vector<std::function<bool()>> late_;
static void stopNotes(uint64_t id) {
	for (auto a = after_.begin(); a != after_.end();) a = a->second.id == id ? after_.erase(a) : std::next(a);
	bench().giveUp(id, StemsBench::ALSO);
}
static bool notesOrder(uint64_t id, notes::What what, notes::Order& o) {
	const Facts* f = lib().get(id);
	if (!f || !f->bad.empty() || f->missing) return say("This file cannot be read", true), false;
	if (bench().alsoPlace(id) >= 0) return say("Its notes are being looked for already", true), false;
	if (what == notes::PARTS && !bench().has(id)) return say("Take it apart first: the four parts are not there", true), false;
	o.path = f->path, o.parts = bench().file(id), o.what = what, o.grid = f->grid, o.threads = StemsBench::threads();
	return true;
}
/// The whole piece in a MIDI file; `to` empty: asked.
static void notesToFile(uint64_t id, notes::What what, bool sixteenths, std::string to = "") {
	notes::Order o;
	if (!notesOrder(id, what, o)) return;
	if (sixteenths && !o.grid.ok()) return say("This piece has no grid: its notes can only be written as they are played", true);
	if (to.empty()) {
		std::string name = lib().get(id)->shown() + ".mid";
		for (char& c : name) if (std::strchr("<>:\"/\\|?*", c) || uint8_t(c) < 32) c = '-';
		osdialog_filters* t = osdialog_filters_parse("MIDI file:mid");
		char* p = osdialog_file(OSDIALOG_SAVE, H().recordings().c_str(), name.c_str(), t);
		osdialog_filters_free(t);
		if (!p) return;
		to = p, std::free(p);
	}
	if (string::lowercase(system::getExtension(to)) != ".mid") {  // Windows asked about the name without it: what is there under the whole name stays
		const std::string typed = to;
		to += ".mid";
		for (int n = 2; system::exists(to); n++) to = string::f("%s %d.mid", typed.c_str(), n);
	}
	o.to = to, o.sixteenths = sixteenths;
	say("Its notes are being looked for…");
	bench().also(id, [o](const Gate& g, std::atomic<float>& done, std::string& said) {
		if (!notes::write(o, g, done, said)) return false;
		return said += " in " + system::getFilename(o.to), true;
	});
}
static const char* const kWhole[] = {"As a melody, or chords", "As a bass line", "As a drum beat"};
static const notes::What kWholeIs[] = {notes::MELODY, notes::BASSLINE, notes::BEAT};
/// `bars` of what a deck plays, from its loop or from the bar it is in, into the steps of a machine.
/// `part`: one of the four; -1: the whole sound, heard as `what`.
static void notesToMachine(int64_t module, int d, int bars, int part, notes::What what, int64_t target) {
	Seat* s = seatOf(module);
	if (!s) return;
	const DeckView k = s->table.look().deck[d];
	const uint64_t id = k.id;
	if (!k.loaded || !id) return say("This deck is empty", true);
	if (!k.grid.ok()) return say("This piece has no grid: tap its tempo first", true);
	notes::Order o;
	if (!notesOrder(id, part >= 0 ? notes::PARTS : what, o)) return;
	const Grid g = o.grid = k.grid;
	double from = k.loop && k.loopIn >= 0.0 ? g.snap(k.loopIn, 0.25) : g.secondsAt(4.0 * std::floor(g.beatAt(k.pos) / 4.0 + 1e-4));
	while (from < -g.beat() / 8) from += 4 * g.beat();
	o.from = std::max(0.0, from - 0.4), o.until = from + bars * 4 * g.beat() + 0.1;
	// what the deck plays higher than the file: its key, that acts with KEY LOCK only; without it, the record that turns faster
	const double sung = s->table.v[deckParam(d, D_KEYLOCK)] > 0.5f ? double(s->table.v[deckParam(d, D_KEY)]) : k.speed > 0.05 ? 12.0 * std::log2(k.speed) : 0.0;
	const int up = int(std::lround(sung)), steps = bars * 16;
	auto lines = std::make_shared<std::vector<notes::Line>>();
	// given to the machine, then said as the machine answers
	auto pour = [=, asked = uint32_t(0), since = 0.0]() mutable {
		using Link = core::AppLink;
		Item* i = H().find(target);
		Instrument* m = i ? dynamic_cast<Instrument*>(i->m) : nullptr;
		if (!m) return say("The machine has left the session", true), true;
		const size_t n = part >= 0 ? size_t(part) : 0;
		if (n >= lines->size()) return true;
		const notes::Line& l = (*lines)[n];
		core::StepClip c, b[4];
		const int count = l.drums ? notes::beatOf(l.notes, from, g, steps, b) : notes::clipOf(l.notes, from, g, steps, up, c);
		if (!count) return say("No note was found in these bars", true), true;
		const double now = system::getTime();
		if (since == 0.0) since = now;
		if (!m->app.lock()) return false;
		Link& a = m->app;
		const bool late = now - since > 3.0;
		Link::Took t;
		if (asked && a.took.serial == asked) t = a.took;
		else if (late) { if (asked) a.pasteAsk = a.took.serial; }  // taken back: it must not come later
		else if (!asked && a.pasteAsk == a.took.serial) {
			for (int q = 0; q < 4; q++) a.beat[q] = b[q];
			if (!l.drums) a.edit = c;
			a.pasteBeat = l.drums, asked = ++a.pasteAsk, since = now;
			a.ask(l.drums ? Link::W_BEAT : Link::W_PASTE);
		}
		a.unlock();
		if (!t.serial && !late) return false;
		const char *name = i->name.c_str(), *what = l.name.c_str();
		if (!t.serial) say(string::f("%s does not answer: nothing was written. Is it switched off?", name), true);
		else if (!t.done) say(string::f("%s did not take them: %s", name, t.why[0] ? t.why : "not now"), true);
		else if (t.length < steps) say(string::f("%s: the first %d steps of %d into %s, it holds no more (Undo there takes them back)", what, t.length, steps, name));
		else say(string::f("%s: %d notes, %d steps into %s (Undo there takes them back)", what, count, t.length, name));
		return true;
	};
	if (const uint32_t job = bench().also(id, [o, lines](const Gate& gate, std::atomic<float>& done, std::string& said) { return notes::hear(o, *lines, gate, done, said); })) after_[job] = {id, pour};
}
/// Of the piece `t`; on a deck: into the machines too.
static void notesMenu(ui::Menu* g, int64_t module, uint64_t t, int d) {
	const bool apart = bench().has(t);
	if (bench().alsoPlace(t) >= 0) return g->addChild(createMenuItem("Stop looking for its notes", "", [=] { stopNotes(t); }));
	if (!apart) g->addChild(createMenuLabel("Taken apart (stems), each part has its own notes; whole, choose what it is"));
	if (d >= 0) {
		const bool loop = seatOf(module) && seatOf(module)->table.look().deck[d].loop;
		g->addChild(createMenuLabel(loop ? "From the start of the loop, into the steps of a machine" : "From the bar it plays, into the steps of a machine"));
		for (int bars : {1, 2, 4}) g->addChild(createSubmenuItem(string::f("%d bar%s", bars, bars > 1 ? "s" : ""), "", [=](ui::Menu* c) {
			auto add = [=](const char* name, int part, notes::What what) {
				const bool beat = part == stems::DRUMS || (part < 0 && what == notes::BEAT);
				c->addChild(createSubmenuItem(name, "", [=](ui::Menu* e) {
					int n = 0;
					for (Item& i : H().items) {
						Instrument* m = i.core || i.aux ? nullptr : dynamic_cast<Instrument*>(i.m);
						if (!m || !(beat ? m->beatHas() : m->stepsHas())) continue;
						e->addChild(createMenuItem(i.name, "", [=, to = i.id] { notesToMachine(module, d, bars, part, what, to); })), n++;
					}
					if (!n) e->addChild(createMenuLabel(beat ? "Add FORÊT to the session: it takes the rhythm" : "No machine with steps in this session"));
				}));
			};
			if (apart) add("Drums", stems::DRUMS, notes::PARTS), add("Bass", stems::BASS, notes::PARTS), add("Voice", stems::VOICE, notes::PARTS), add("Rest", stems::REST, notes::PARTS);
			else for (int k = 0; k < 3; k++) add(kWhole[k], -1, kWholeIs[k]);
		}));
		g->addChild(new ui::MenuSeparator);
	}
	for (bool six : {false, true}) g->addChild(createSubmenuItem(six ? "The whole piece to a MIDI file, on the sixteenths" : "The whole piece to a MIDI file, as played", "", [=](ui::Menu* c) {
		if (apart) c->addChild(createMenuItem("Its four parts", "four tracks", [=] { notesToFile(t, notes::PARTS, six); }));
		for (int k = 0; k < 3; k++) c->addChild(createMenuItem(kWhole[k], "", [=] { notesToFile(t, kWholeIs[k], six); }));
	}));
}
static void partsStep() {
	for (size_t k = 0; k < late_.size();) late_[k]() ? void(late_.erase(late_.begin() + k)) : void(k++);
	StemsBench::News n;
	while (bench().step(n)) {
		if (n.kind == StemsBench::MODEL && n.ok) {
			for (uint64_t id : wanted_) if (const Facts* f = lib().get(id)) bench().take(*f);
			wanted_.clear(), say("The model of the stems is there");
		}
		else if (!n.ok && !n.said.empty()) say(n.kind == StemsBench::MODEL ? "The model of the stems: " + n.said : named(n.id) + ": " + n.said, true);
		else if (n.kind == StemsBench::ALSO && n.ok && !n.said.empty()) say(n.said);
		if (n.kind == StemsBench::ALSO)
			if (auto a = after_.find(n.number); a != after_.end()) {
				if (n.ok) late_.push_back(std::move(a->second.then));
				after_.erase(a);
			}
	}
	for (size_t k = 0; k < parting_.size();) {
		Parting& l = parting_[k];
		Seat* s = seatOf(l.module);
		Shown* w = s ? &four_[l.module].d[l.deck] : nullptr;
		if (w && w->track != l.track) w = nullptr;  // another piece since
		if (!w) *l.stop = true;
		if (l.ready.wait_for(std::chrono::seconds(0)) != std::future_status::ready || (w && s->table.given(l.deck))) { k++; continue; }  // its piece first: there is one place
		Parting::Got g;
		try { g = l.ready.get(); }
		catch (std::exception&) { g.why = "too big for the memory left"; }
		if (g.gone) {
			bench().forget(l.id);
			say(named(l.id) + ": " + g.why, true);
			if (w) w->parts = false;
		}
		else if (!w) {}
		else if (!g.stems) w->missed = true, say(named(l.id) + ": " + g.why + ". Click its stems to try again", true);
		else if (s->table.look().deck[l.deck].id != l.id) w->parts = false;  // taken off, or not there yet
		else {
			auto p = std::make_unique<Prepared>();
			p->track = l.track, p->onset = l.onset, p->stems = g.stems, p->parts = true;
			s->table.give(l.deck, p.release());
		}
		parting_.erase(parting_.begin() + k);
	}
}

void decksStep() {
	const double now = system::getTime();
	static double last = now;
	const double dt = std::max(0.0, std::min(0.1, now - last));
	last = now;
	bool any = false, plays = false;
	for (Item& i : H().items) {
		Seat* s = dynamic_cast<Seat*>(i.m);
		if (!s) continue;
		any = true;
		s->table.sweep();
		for (core::Insert& f : s->fx) f.serviceUi();
		const View v = s->table.look();
		Four& four = four_[i.id];
		if (const int64_t a = s->loadAsk.exchange(0)) {
			const int d = int(a >> 1) & 3;
			const uint64_t id = uint64_t(a) >> 3 ? uint64_t(a) >> 3 : chosen_;
			if (id) put(i.id, d, id);
			else say("Choose a piece first, in the list or with Browse", true);
		}
		uint32_t state = 0;  // of the stems, for the Push
		for (int d = 0; d < kDecks; d++)
			if (const uint64_t id = v.deck[d].id) {
				const int place = bench().place(id);
				const StemsBench::Model m = bench().model();
				const bool coming = m == StemsBench::COMING || m == StemsBench::MAKING;
				state |= uint32_t((place == 0 ? 2 : place > 0 || (coming && wanted_.count(id)) ? 1 : bench().has(id) && !four.d[d].missed ? 3 : 0) + (m == StemsBench::NONE ? 4 : coming ? 8 : 0)) << (8 * d);
			}
		s->stemState = state;
		if (const uint32_t asked = s->stemAsk.exchange(0))
			for (int d = 0; d < kDecks; d++)
				if (const uint64_t id = (asked >> d) & 1 ? v.deck[d].id : 0) {
					if (bench().has(id)) { if (Shown& w = four.d[d]; w.missed) w.parts = w.missed = false; }
					else if (bench().model() == StemsBench::NONE) say("The stems need a model: ask for it in the page of CONFLUENCE, under the cues", true);
					else takeApart(id, true);
				}
		if (static std::map<int64_t, uint32_t> seen; seen[i.id] != s->shelfAsk.load()) seen[i.id] = s->shelfAsk.load(), shelf(*s, v);
		for (int d = 0; d < kDecks; d++) {
			Seat::Piece& p = s->piece[d];
			const DeckView& k = v.deck[d];
			Shown& w = four.d[d];
			plays = plays || k.playing;
			if (p.want) {  // a session opened
				p.want = false;
				const double at = p.at;
				if (const uint64_t id = system::isFile(p.path) ? lib().addFile(p.path) : 0) put(i.id, d, id, at);
				else say("Not found: " + p.path, true), backTo(i.id, d, true);
			}
			if (w.seekWait > 0 && --w.seekWait == 0) s->ask(A_SEEK, d, w.seekAt), s->ask(A_CUE, d, 1.0), s->ask(A_CUE, d, 0.0);
			if (k.track != w.previous.track) {
				if (!k.track && p.id && !p.wait && !p.want && now - w.given > 0.25) bare(*s, i.id, d);  // taken off by a DJ controller
				w.previous = k, w.pos = k.pos;
			}
			else if (k.edition != w.previous.edition) {
				// A and B may have the same file. Save only what changed here:
				// the other deck's cues may be newer than this deck's copy.
				const DeckView& last = w.previous;
				if (const Facts* f = k.id ? lib().get(k.id) : nullptr) {
					const Facts was = *f;
					if (std::fabs(k.grid.bpm - last.grid.bpm) > 1e-6 || std::fabs(k.grid.first - last.grid.first) > 1e-6) lib().setGrid(k.id, k.grid);
					for (int n = 0; n < kCues; n++) {
						if (last.cueOn[n] == k.cueOn[n] && (!k.cueOn[n] || (std::fabs(last.cueAt[n] - k.cueAt[n]) < 1e-6
							&& std::fabs(last.cueLen[n] - k.cueLen[n]) < 1e-6 && last.colour[n] == k.colour[n]))) continue;
						Cue c = was.cue[n];
						c.used = k.cueOn[n], c.at = k.cueAt[n], c.len = k.cueLen[n], c.colour = k.colour[n];
						if (!c.used) c = Cue();
						lib().setCue(k.id, n, c);
					}
				}
				w.previous = k;
			}
			// the picture runs between two looks at the deck
			w.pos += dt * k.speed * (k.playing && !k.touched ? 1.0 : 0.0);
			if (std::fabs(k.pos - w.pos) > 0.08 || !k.playing) w.pos = k.pos;
			else w.pos += (k.pos - w.pos) * 0.12;
			if (k.playing && k.peak > 0.01f && (w.heard += dt) > 60.0 && !w.counted && k.id) w.counted = true, lib().played(k.id);
			if (w.track && k.id && w.track->facts.id == k.id && !w.parts && bench().has(k.id)) bring(i.id, d, k.id);
		}
	}
	for (auto it = four_.begin(); it != four_.end();) {
		if (H().find(it->first)) { ++it; continue; }
		for (Shown& w : it->second.d) w.clear();
		it = four_.erase(it);
	}
	{  // the DJ controllers: they play the first table
		static View v;
		static float set[kParams] = {};
		int64_t at = -1;
		for (Item& i : H().items)
			if (Seat* s = at < 0 ? dynamic_cast<Seat*>(i.m) : nullptr) {
				at = i.id, v = s->table.look();
				for (int p = 0; p < kParams; p++) set[p] = i.m->params[p].getValue();
			}
		dj::step(at >= 0, v, set);
		if (const std::string t = dj::said(); !t.empty()) say(t);
		if (const int n = dj::moved()) walk(n);
		if (int d = dj::load(); d && at >= 0) {
			if (d == 5) d = freeDeck(*seatOf(at), kDecks) + 1;
			if (!d) say("Every deck plays: stop one first", true);
			else if (chosen_) put(at, d - 1, chosen_), listTaken();
			else say("Choose a piece first, in the list or with the knob of the controller", true);
		}
	}
	if (!any && !lib_) return;
	{  // the files wait while a deck plays and the sound takes much of the time it has; with no table any more, what was begun goes on to its end
		const float load = appeng::meter().average.load(), worst = appeng::meter().worst.load();
		heavy_ = (plays || !any) && (heavy_ ? load > 0.25f || worst > 0.5f : load > 0.4f || worst > 0.75f);
		lib().rest(paused_ || heavy_ || !any), bench().rest(heavy_);
	}
	lib().step(), partsStep();
	for (size_t n = 0; n < loading_.size();) {
		Loading& l = loading_[n];
		if (l.ready.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { n++; continue; }
		Ready p;
		try { p = l.ready.get(); }
		catch (std::exception&) {}
		if (Seat* s = seatOf(l.module); s && s->piece[l.deck].turn == l.turn && !p.piece) backTo(l.module, l.deck, l.at >= 0.0), say(kFull, true);
		else if (s && s->piece[l.deck].turn == l.turn) {
			s->piece[l.deck].wait = false;
			Shown& w = four_[l.module].d[l.deck];
			w.clear();
			w.track = l.track, w.art = p.art, w.heard = 0.0, w.counted = false, w.onset = p.piece->onset, w.given = now;
			w.seekAt = l.at, w.seekWait = l.at >= 0.0 ? 6 : 0;
			s->table.give(l.deck, p.piece.release());
		}
		loading_.erase(loading_.begin() + n);
	}
}

// ------------------------------------------------------------------ the page

struct Page;
static Page* page_ = nullptr;
static const char* const kTabs[4] = {"ROLL", "EFFECT", "KEY", "GRID"};
static const char* const kCurves[3] = {"A long blend", "Between the two", "Cuts at once"};

struct Page : Zones {
	int64_t id = -1;
	Seat* s = nullptr;
	engine::Module* m = nullptr;
	View v;
	int decks = 2, tab[kDecks] = {};
	float seconds = 8.f;  // across the pictures that run
	Field* words_;
	// the list
	Search q;
	std::vector<uint64_t> rows;
	uint32_t edition = ~0u;
	double readAt = 0.0;
	std::string asked;
	uint64_t mixedWith = 0;  // what led when "What mixes now" was read
	int mixedAt = 0;         // and the tempo
	float scroll = 0.f, side = 0.f, tall = 100.f;
	static constexpr float kRow = 22.f;
	uint64_t carried = 0;  // dragged to a deck
	bool big = false, byItself = false, thin = false;  // the list in the place of the decks; opened by a search or a controller, it closes when a piece is taken; no room for it under them
	std::vector<std::pair<Rect, int>> places;  // where a piece can be let go
	int below = 0;  // the tab under the decks, kBelow

	Page() {
		words_ = new Field;
		words_->placeholder = "Search: a name, bpm:138-144, key:8A, genre:psy, unplayed…";
		words_->enter = [this] { loadChosen(-1); };
		addChild(words_);
		q.sort = Sort::ARTIST, q.sorted = true;
		page_ = this;
	}
	~Page() { if (page_ == this) page_ = nullptr; }
	float at(int p) const { return m->params[p].getValue(); }
	void set(int p, float x) { APP->engine->setParamValue(m, p, x); }
	void flip(int p) { set(p, at(p) > 0.5f ? 0.f : 1.f); }
	bool on(int d, int p) const { return at(deckParam(d, p)) > 0.5f; }
	Shown& w(int d) { return four_[id].d[d]; }
	static std::string clock(double t) { const int n = int(std::max(0.0, t)); return string::f("%d:%02d", n / 60, n % 60); }

	void step() override {
		s = seatOf(id = current());
		m = s ? H().find(id)->m : nullptr;
		words_->visible = s && (thin || !below);
		if (s) v = s->table.look(), read();
		OpaqueWidget::step();
	}
	void loadChosen(int d) {
		if (!s || !chosen_) return;
		if (d < 0) d = freeDeck(*s, decks);
		if (d < 0) return say("Every deck plays: stop one first", true);
		put(id, d, chosen_), taken();
	}
	void sought() { below = 0; if (thin && !big) big = byItself = true; }
	void taken() { if (byItself) big = byItself = false; }

	// --- the pictures ----------------------------------------------------------------------------
	static constexpr int kTile = 2048, kTileH = 64;
	static void column(uint8_t* px, int stride, int h, const WaveColumn& c, NVGcolor hue) {
		const float half = h / 2.f, top = half * c.peak / 255.f, lo = top * c.low / 255.f, mi = top * c.mid / 255.f, hi = top * c.high / 255.f;
		for (int y = 0; y < h; y++) {
			const float d = std::fabs(y + 0.5f - half);
			NVGcolor k = nvgRGBA(0, 0, 0, 0);
			if (d < hi) k = nvgRGB(0xFF, 0xF6, 0xE0);
			else if (d < mi) k = nvgLerpRGBA(hue, nvgRGB(0xFF, 0xF6, 0xE0), 0.35f);
			else if (d < lo) k = hue;
			else if (d < top) k = nvgRGBAf(hue.r * 0.45f, hue.g * 0.45f, hue.b * 0.45f, 1.f);
			uint8_t* p = px + size_t(y) * stride;
			p[0] = uint8_t(k.r * 255.f), p[1] = uint8_t(k.g * 255.f), p[2] = uint8_t(k.b * 255.f), p[3] = uint8_t(k.a * 255.f);
		}
	}
	int tileOf(int d, int n) {
		Shown& h = w(d);
		const auto& wave = h.track->wave;
		if (h.tile.empty()) h.tile.assign(wave.size() / kTile + 1, -1);
		if (n < 0 || n >= int(h.tile.size())) return -1;
		if (h.tile[n] < 0) {
			std::vector<uint8_t> px(kTile * kTileH * 4, 0);
			for (int x = 0; x < kTile && size_t(n) * kTile + x < wave.size(); x++) column(&px[x * 4], kTile * 4, kTileH, wave[size_t(n) * kTile + x], kHue[d]);
			h.tile[n] = nvgCreateImageRGBA(vg, kTile, kTileH, NVG_IMAGE_GENERATE_MIPMAPS, px.data());
		}
		return h.tile[n];
	}
	int wholeOf(int d) {
		Shown& h = w(d);
		if (h.whole < 0) {
			constexpr int W = 1024, T = 32;
			const auto& wave = h.track->wave;
			std::vector<uint8_t> px(W * T * 4, 0);
			for (int x = 0; x < W && !wave.empty(); x++) {
				const size_t a = wave.size() * x / W, b = std::max(a + 1, wave.size() * (x + 1) / W);
				int p = 0, sum[4] = {};
				for (size_t i = a; i < b; i++) p = std::max<int>(p, wave[i].peak), sum[0] += wave[i].peak, sum[1] += wave[i].low, sum[2] += wave[i].mid, sum[3] += wave[i].high;
				WaveColumn c;
				const int n = int(b - a);
				c.peak = uint8_t((p + sum[0] / n) / 2), c.low = uint8_t(sum[1] / n), c.mid = uint8_t(sum[2] / n), c.high = uint8_t(sum[3] / n);
				column(&px[x * 4], W * 4, T, c, kHue[d]);
			}
			h.whole = nvgCreateImageRGBA(vg, W, T, 0, px.data());
		}
		return h.whole;
	}
	void image(Rect r, Rect whole, int img, float a = 1.f) {
		nvgBeginPath(vg), nvgRect(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
		nvgFillPaint(vg, nvgImagePattern(vg, whole.pos.x, whole.pos.y, whole.size.x, whole.size.y, 0.f, img, a)), nvgFill(vg);
	}
	/// The piece as it runs: the line in the middle is what is heard. Beats of the same length on every deck in time.
	void running(Rect r, int d) {
		const DeckView& k = v.deck[d];
		Shown& h = w(d);
		kit::box(vg, r, hex(0x080706), 0.f);
		const float mid = r.getCenter().x;
		if (h.track && k.loaded) {
			const double speed = std::max(0.05, k.speed), col = r.size.x / (seconds * kWaveRate * speed);  // pixels a column
			auto xOf = [&](double t) { return float(mid + (t - h.pos) * kWaveRate * col); };
			nvgSave(vg), nvgIntersectScissor(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
			if (k.loopIn >= 0.0 && k.loopOut > k.loopIn) kit::box(vg, Rect(Vec(xOf(k.loopIn), r.pos.y), Vec(xOf(k.loopOut) - xOf(k.loopIn), r.size.y)), hex(kGreen, k.loop ? 0.28f : 0.1f), 0.f);
			const double c0 = h.pos * kWaveRate - r.size.x / 2.0 / col;
			for (int n = std::max(0, int(std::floor(c0 / kTile))); n * double(kTile) < c0 + r.size.x / col; n++) {
				const int img = tileOf(d, n);
				if (img <= 0) break;
				const Rect all(Vec(float(mid + (n * double(kTile) - h.pos * kWaveRate) * col), r.pos.y + 2.f), Vec(float(kTile * col), r.size.y - 4.f));
				image(all.intersect(r), all, img);
			}
			if (k.grid.ok()) {
				const double a = k.grid.beatAt(h.pos - seconds * speed / 2.0), b = k.grid.beatAt(h.pos + seconds * speed / 2.0);
				const bool bars = b - a > r.size.x / 7.f;
				for (int64_t n = int64_t(std::ceil(a)); n <= int64_t(b); n++) {
					const bool bar = ((n % 4) + 4) % 4 == 0;
					if (bars && !bar) continue;
					const float x = xOf(k.grid.secondsAt(double(n)));
					kit::box(vg, Rect(Vec(x - 0.5f, r.pos.y), Vec(1.f, bar ? r.size.y : r.size.y * 0.22f)), hex(kText, bar ? 0.6f : 0.4f), 0.f);
					if (bar) kit::box(vg, Rect(Vec(x - 2.f, r.pos.y), Vec(4.f, 3.f)), hex(kRed), 0.f);
				}
			}
			auto flag = [&](double t, NVGcolor c, const std::string& n) {
				const float x = xOf(t);
				if (x < r.pos.x - 20.f || x > r.getRight() + 20.f) return;
				kit::box(vg, Rect(Vec(x - 1.f, r.pos.y), Vec(2.f, r.size.y)), c, 0.f);
				kit::box(vg, Rect(Vec(x, r.getBottom() - 13.f), Vec(13.f, 13.f)), c, 0.f);
				text(vg, x + 6.5f, r.getBottom() - 6.f, n, 11.f, hex(kGround), NVG_ALIGN_CENTER, true);
			};
			flag(k.cue, hex(kAccent), "C");
			for (int n = 0; n < kCues; n++) if (k.cueOn[n]) flag(k.cueAt[n], kCueHue[k.colour[n] & 7], string::f("%d", n + 1));
			nvgRestore(vg);
			const double by = 1.0 / (kWaveRate * col);
			Zone& z = zone(r, [=] { s->ask(A_TOUCH, d, 1.0); });
			z.shape = 2, z.drag = [=](Vec m, Vec) { s->ask(A_DRAG, d, -m.x * by); }, z.end = [=] { s->ask(A_TOUCH, d, 0.0); };
		}
		else zone(r), text(vg, mid, r.getCenter().y, s->piece[d].wait ? "Loading…" : string::f("Deck %s: drop a piece here", kLetter[d]), 13.f, hex(kFaint), NVG_ALIGN_CENTER);
		zones.back().wheel = [this](float y) { if (const int notch = core::wheelNotch(y)) seconds = math::clamp(seconds * (notch > 0 ? 0.8f : 1.25f), 1.f, 40.f); };
		kit::box(vg, Rect(Vec(mid - 1.f, r.pos.y), Vec(2.f, r.size.y)), hex(kRed), 0.f);
		kit::box(vg, Rect(r.pos, Vec(20.f, r.size.y)), hex(kGround, 0.75f), 0.f);
		text(vg, r.pos.x + 10.f, r.getCenter().y, kLetter[d], 15.f, kHue[d], NVG_ALIGN_CENTER, true);
		words[string::f("WAVE %s", kLetter[d])] = r;
		places.push_back({r, d});
	}

	// --- a deck ------------------------------------------------------------------------------------
	void overview(Rect r, int d) {
		const DeckView& k = v.deck[d];
		Shown& h = w(d);
		kit::box(vg, r, hex(0x080706), 3.f);
		words[string::f("OVERVIEW %s", kLetter[d])] = r;
		if (!h.track || !k.loaded) return;
		const double len = std::max(1.0, h.track->seconds());
		auto xOf = [&](double t) { return r.pos.x + float(std::max(0.0, std::min(1.0, t / len))) * r.size.x; };
		image(r, r, wholeOf(d));
		kit::box(vg, Rect(r.pos, Vec(xOf(h.pos) - r.pos.x, r.size.y)), hex(kGround, 0.6f), 0.f);
		if (k.loop) kit::box(vg, Rect(Vec(xOf(k.loopIn), r.pos.y), Vec(std::max(2.f, xOf(k.loopOut) - xOf(k.loopIn)), r.size.y)), hex(kGreen, 0.5f), 0.f);
		for (int n = 0; n < kCues; n++) if (k.cueOn[n]) kit::box(vg, Rect(Vec(xOf(k.cueAt[n]) - 1.f, r.pos.y), Vec(2.f, r.size.y)), kCueHue[k.colour[n] & 7], 0.f);
		kit::box(vg, Rect(Vec(xOf(h.pos) - 1.f, r.pos.y - 1.f), Vec(2.f, r.size.y + 2.f)), hex(kText), 0.f);
		const float from = pressPos.x;
		(void) from;
		Zone& z = zone(r, [=] { s->ask(A_SEEK, d, (mouse.x - r.pos.x) / r.size.x * len); });
		z.drag = [=](Vec, Vec) { s->ask(A_SEEK, d, math::clamp((mouse.x - r.pos.x) / r.size.x, 0.f, 1.f) * len); };
	}
	void rangeMenu(ui::Menu* g, int d) {
		for (int n = 0; n < 4; n++) g->addChild(createMenuItem(string::f("± %d %%", int(kRanges[n] * 100.0 + 0.5)), CHECKMARK(int(at(deckParam(d, D_RANGE)) + 0.5f) == n), [=] {
			const double t = at(deckParam(d, D_TEMPO)) * kRanges[math::clamp(int(at(deckParam(d, D_RANGE)) + 0.5f), 0, 3)];  // the tempo stays
			set(deckParam(d, D_RANGE), float(n)), set(deckParam(d, D_TEMPO), float(std::max(-1.0, std::min(1.0, t / kRanges[n]))));
		}));
	}
	void jumpMenu(ui::Menu* g, int d) {
		const int now = math::clamp(int(at(deckParam(d, D_JUMP)) + 0.5f), 0, kSizeCount - 1);
		g->addChild(createMenuLabel("The jump, in beats"));
		for (int n = 5; n < kSizeCount; n++) g->addChild(createMenuItem(string::f("%d", int(kSizes[n])), CHECKMARK(n == now), [=] { set(deckParam(d, D_JUMP), float(n)); }));
	}
	void deckMenu(int d) {
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Deck %s", kLetter[d])));
		menu->addChild(createMenuItem("Take the piece off", "", [=] { bare(*s, id, d), s->ask(A_EJECT, d); }, v.deck[d].playing));
		for (int o = 0; o < kDecks; o++)
			if (o != d && v.deck[o].loaded) menu->addChild(createMenuItem(string::f("The piece of deck %s, at the same place", kLetter[o]), "", [=] { twin(id, o, d); }, v.deck[d].playing));
		menu->addChild(new ui::MenuSeparator);
		for (int p : {D_QUANT, D_SLIP, D_KEYLOCK}) menu->addChild(createCheckMenuItem(deckDef(p).name, "", [=] { return on(d, p); }, [=] { flip(deckParam(d, p)); }));
		menu->addChild(createSubmenuItem("Range of the tempo", "", [=](ui::Menu* g) { rangeMenu(g, d); }));
	}
	void deck(Rect r, int d, bool tall) {
		const DeckView& k = v.deck[d];
		const NVGcolor hue = kHue[d];
		const Facts* f = s->piece[d].id ? lib().get(s->piece[d].id) : nullptr;
		const std::string L = std::string(" ") + kLetter[d];
		const bool full = k.loaded, flash = std::fmod(system::getTime(), 0.6) < 0.3;
		kit::box(vg, r, hex(kPanel), 6.f);
		if (k.leads) frame(vg, r, alpha(hue, 0.6f), 6.f);
		places.push_back({r, d});
		const float x = r.pos.x + 8.f, inner = r.size.x - 16.f - 34.f;
		float y = r.pos.y + 6.f;
		// who
		kit::box(vg, Rect(Vec(x, y), Vec(26, 30)), alpha(hue, full ? 1.f : 0.25f), 4.f);
		text(vg, x + 13.f, y + 15.5f, kLetter[d], 18.f, hex(kGround), NVG_ALIGN_CENTER, true);
		zone(Rect(Vec(x, y), Vec(26, 30)), [=] { deckMenu(d); }).menu = [=] { deckMenu(d); };
		Shown& on_ = w(d);
		if (on_.art && on_.cover < 0) on_.cover = nvgCreateImageRGBA(vg, kArt, kArt, 0, on_.art->data());
		const float cv = on_.cover > 0 ? 34.f : 0.f;
		if (cv > 0.f) {
			const Rect b(Vec(x + 30.f, y), Vec(30, 30));
			nvgBeginPath(vg), nvgRoundedRect(vg, b.pos.x, b.pos.y, b.size.x, b.size.y, 3.f), nvgFillPaint(vg, nvgImagePattern(vg, b.pos.x, b.pos.y, b.size.x, b.size.y, 0.f, on_.cover, 1.f)), nvgFill(vg);
		}
		const float num = 150.f, tw = inner - 34.f - cv - num;
		text(vg, x + 34.f + cv, y + 8.f, f ? (f->title.empty() ? system::getStem(f->path) : f->title) : s->piece[d].wait ? "Loading…" : "Empty", 14.f, hex(full ? kText : kFaint), NVG_ALIGN_LEFT, true, tw);
		text(vg, x + 34.f + cv, y + 23.f, f ? f->artist : "", 12.f, hex(kDim), NVG_ALIGN_LEFT, false, tw);
		if (full) {
			const float nx = x + inner;
			text(vg, nx, y + 9.f, k.grid.ok() ? string::f("%.2f", k.bpm) : "no grid", 18.f, hue, NVG_ALIGN_RIGHT, true);
			const double left = h(d) ? (h(d)->seconds() - w(d).pos) / std::max(0.05, k.speed) : 0.0;
			text(vg, nx, y + 25.f, "-" + clock(left), 13.f, hex(left < 30.0 && k.playing && flash ? kRed : kText), NVG_ALIGN_RIGHT);
			const int shift = int(std::lround(at(deckParam(d, D_KEY))));
			if (f && f->key >= 0) {
				const int key = f->key < 12 ? (f->key + shift + 24) % 12 : 12 + (f->key - 12 + shift + 24) % 12;
				text(vg, nx - 80.f, y + 9.f, wheelName(key), 14.f, hex(kGreen), NVG_ALIGN_RIGHT, true);
				text(vg, nx - 80.f, y + 25.f, keyName(key), 12.f, hex(kDim), NVG_ALIGN_RIGHT);
			}
		}
		y += 35.f;
		overview(Rect(Vec(x, y), Vec(inner, tall ? 30.f : 22.f)), d);
		y += tall ? 35.f : 26.f;
		// play
		const float bh = tall ? 30.f : 24.f;
		float bx = x;
		auto next = [&](float bw) { const Rect b(Vec(bx, y), Vec(bw, bh)); bx += bw + 4.f; return b; };
		const bool compact = inner < 246.f;
		hold(next(compact ? 34 : 44), "CUE", false, [=](bool on) { s->ask(A_CUE, d, on ? 1.0 : 0.0); }, hex(kAccent), full, 13.f, "CUE" + L);
		btn(next(compact ? 42 : 54), k.waits ? "WAITS" : k.playing ? "STOP" : "PLAY", k.playing || (k.waits && flash), [=] { s->ask(A_PLAY, d); }, hex(kGreen), full, 13.f, "PLAY" + L);
		btn(next(compact ? 36 : 44), "SYNC", on(d, D_SYNC), [=] { flip(deckParam(d, D_SYNC)); }, hex(0xF0D850), true, 12.f, "SYNC" + L);
		if (inner >= 290.f && full && v.alive && k.playing && !k.leads) {  // how far from the beat
			const Rect g = next(40);
			const float off = math::clamp(float(k.phase - std::round(k.phase)), -0.5f, 0.5f);
			kit::box(vg, Rect(g.pos.plus(Vec(0, bh / 2 - 3)), Vec(40, 6)), hex(kGround), 3.f);
			kit::box(vg, Rect(g.pos.plus(Vec(18.f + off * 36.f, bh / 2 - 5)), Vec(4, 10)), std::fabs(off) < 0.03f ? hex(kGreen) : hex(kRed), 1.f);
		}
		else if (inner >= 290.f) bx += 44.f;
		// the loop, the jump
		const int size = math::clamp(int(at(deckParam(d, D_LOOP)) + 0.5f), 0, kSizeCount - 1), jump = math::clamp(int(at(deckParam(d, D_JUMP)) + 0.5f), 0, kSizeCount - 1);
		char t[16];
		const bool wide = inner > 400.f;
		if (wide) btn(next(26), "IN", false, [=] { s->ask(A_LOOP_IN, d); }, hex(kGreen), full, 11.f, "IN" + L), btn(next(30), "OUT", false, [=] { s->ask(A_LOOP_OUT, d); }, hex(kGreen), full, 11.f, "OUT" + L);
		btn(next(20), "‹", false, [=] { s->ask(A_LOOP_HALF, d); }, hex(kGreen), true, 15.f, "HALF" + L);
		stepText(kSizeSteps, size, t, sizeof(t));
		btn(next(44), std::string("loop ") + t, k.loop, [=] { s->ask(A_LOOP_TOGGLE, d); }, hex(kGreen), full, 11.5f, "LOOP" + L);
		btn(next(20), "›", false, [=] { s->ask(A_LOOP_TWICE, d); }, hex(kGreen), true, 15.f, "TWICE" + L);
		if (x + inner - bx > 88.f) {
			btn(next(24), "‹‹", false, [=] { s->ask(A_JUMP, d, -kSizes[jump]); }, hue, full, 13.f, "BACK" + L);
			stepText(kSizeSteps, jump, t, sizeof(t));
			list(next(std::max(36.f, std::min(48.f, x + inner - bx - 28.f))), t, [=](ui::Menu* g) { jumpMenu(g, d); }, true, "JUMP" + L);
			btn(next(24), "››", false, [=] { s->ask(A_JUMP, d, kSizes[jump]); }, hue, full, 13.f, "ON" + L);
		}
		y += bh + 5.f;
		// the cues
		const float cw = (inner + 4.f) / 8.f, ch = tall ? 28.f : 22.f;
		for (int n = 0; n < kCues; n++) {
			const Rect c(Vec(x + n * cw, y), Vec(cw - 4.f, ch));
			const bool there = k.cueOn[n];
			const std::string name = f && there && !f->cue[n].name.empty() ? f->cue[n].name : string::f(there && k.cueLen[n] > 0.0 ? "%d loop" : "%d", n + 1);
			kit::box(vg, c, there ? alpha(kCueHue[k.colour[n] & 7], over(c) ? 1.f : 0.85f) : hex(over(c) && full ? kHover : kRaised), 4.f);
			text(vg, c.getCenter().x, c.getCenter().y, name, 12.f, hex(there ? kGround : kFaint), NVG_ALIGN_CENTER, there, c.size.x - 4.f);
			words[string::f("CUE %d", n + 1) + L] = c;
			if (full) zone(c, [=] { s->ask(A_HOT, d, 0.0, n); }).menu = [=] { cueMenu(d, n); };
		}
		y += ch + 5.f;
		parts(Rect(Vec(x, y), Vec(inner, tall ? 20.f : 19.f)), d, f);
		y += 25.f;
		if (tall) {
			for (int n = 0; n < 4; n++) btn(Rect(Vec(x + n * 58.f, y), Vec(55, 20)), kTabs[n], tab[d] == n, [=] { tab[d] = n; }, hue, true, 11.f, kTabs[n] + L);
			y += 25.f;
			more(Rect(Vec(x, y), Vec(inner, std::max(24.f, r.getBottom() - y - 6.f))), d, f);
		}
		// the tempo
		const Rect tf(Vec(r.getRight() - 32.f, r.pos.y + 20.f), Vec(24.f, r.size.y - 44.f));
		const float tv = (at(deckParam(d, D_TEMPO)) + 1.f) / 2.f, ty = tf.getBottom() - tv * tf.size.y;
		const double range = kRanges[math::clamp(int(at(deckParam(d, D_RANGE)) + 0.5f), 0, 3)];
		kit::box(vg, tf, hex(kGround), 4.f);
		kit::box(vg, Rect(Vec(tf.pos.x + 4.f, tf.getCenter().y - 0.5f), Vec(16, 1)), hex(kFaint), 0.f);
		kit::box(vg, Rect(Vec(tf.pos.x, ty - 5.f), Vec(24, 10)), on(d, D_SYNC) ? hex(kFaint) : hex(kText), 3.f);
		text(vg, tf.getCenter().x, tf.pos.y - 9.f, string::f("%+.1f", (k.grid.ok() && full ? k.speed - 1.0 : at(deckParam(d, D_TEMPO)) * range) * 100.0), 10.5f, hex(kDim), NVG_ALIGN_CENTER);
		text(vg, tf.getCenter().x, tf.getBottom() + 10.f, string::f("±%d", int(range * 100.0 + 0.5)), 10.5f, hex(kDim), NVG_ALIGN_CENTER);
		words["TEMPO" + L] = tf;
		turns(zone(tf), tv, 0.5f, [=](float x) { set(deckParam(d, D_TEMPO), x * 2.f - 1.f); }, true, tf.size.y, float(0.05 / 140.0 / range / 2.0));
	}
	const Track* h(int d) { return w(d).track.get(); }
	/// Voice, drums, bass, the rest: a click cuts or gives back, a slide sets the level, the right button leaves that one alone.
	void parts(Rect r, int d, const Facts* f) {
		const std::string L = std::string(" ") + kLetter[d];
		if (const uint64_t t = v.deck[d].id) {
			const bool now = bench().alsoPlace(t) >= 0;
			list(Rect(Vec(r.getRight() - 56.f, r.pos.y), Vec(56, r.size.y)), now ? string::f("%d %%", int(bench().done() * 100.f)) : "notes", [=](ui::Menu* g) { notesMenu(g, id, t, d); }, true, "NOTES" + L);
			r.size.x -= 60.f;
		}
		if (v.deck[d].apart) {
			const float cw = (r.size.x + 4.f) / kStemParts;
			for (int q = 0; q < kStemParts; q++) {
				const Rect c(Vec(r.pos.x + q * cw, r.pos.y), Vec(cw - 4.f, r.size.y));
				const int level = stemParam(d, T_VOICE + q);
				const float a = at(level);
				const bool cut = at(stemParam(d, T_XVOICE + q)) > 0.5f, here = over(c) || (holding && held.r.contains(c.getCenter()));
				kit::box(vg, c, hex(kGround), 4.f);
				kit::box(vg, Rect(c.pos, Vec(std::max(4.f, c.size.x * a), c.size.y)), alpha(kPartHue[q], cut ? 0.16f : here ? 1.f : 0.85f), 4.f);
				text(vg, c.getCenter().x, c.getCenter().y + 0.5f, a < 0.995f || (holding && here) ? string::f("%s %d", kPart[q], int(a * 100.f + 0.5f)) : kPart[q], 11.5f, hex(cut ? kDim : a > 0.6f ? kGround : kText), NVG_ALIGN_CENTER, !cut, c.size.x - 6.f);
				if (cut) kit::box(vg, Rect(Vec(c.pos.x + 6.f, c.getCenter().y), Vec(c.size.x - 12.f, 1.5f)), hex(kRed), 0.f);
				words[kPart[q] + L] = c;
				Zone& z = zone(c);
				auto now = std::make_shared<float>(a);
				auto slid = std::make_shared<bool>(false);
				z.shape = 2;
				z.drag = [=](Vec m, Vec all) {
					if (!*slid && std::fabs(all.x) < 4.f) return;
					*now += (*slid ? m.x : all.x) / c.size.x * ((APP->window->getMods() & GLFW_MOD_SHIFT) ? 0.15f : 1.f), *slid = true;
					set(level, math::clamp(*now, 0.f, 1.f));
				};
				z.end = [=] { if (!*slid) s->ask(A_STEM, d, -1.0, q); };
				z.menu = [=] { s->ask(A_STEM_ONLY, d, 1.0, q); };
				z.wheel = [=](float m) { if (const int notch = core::wheelNotch(m)) set(level, math::clamp(a + 0.05f * notch, 0.f, 1.f)); };
			}
			return;
		}
		// not apart: what can be done about it, or how far it is
		const uint64_t piece = v.deck[d].id;
		const StemsBench::Model m = bench().model();
		const int place = piece ? bench().place(piece) : -1;
		std::string t = "Stems: take this piece apart";
		float done = -1.f;
		Fn go = [=] { takeApart(piece, true); };
		if (!piece || !v.deck[d].loaded) t = "Voice   Drums   Bass   Rest", go = nullptr;
		else if (bench().has(piece) && w(d).missed) t = "Stems: not read. Click to try again", go = [=] { w(d).parts = w(d).missed = false; };
		else if (bench().has(piece)) t = "Stems: read from the disk…", go = nullptr;
		else if (place == 0) done = bench().done(), t = heavy_ ? "Taken apart: it waits, the sound first" : string::f("Taken apart: %d %%   (click: give up)", int(done * 100.f)), go = [=] { bench().giveUp(piece, StemsBench::STEMS); };
		else if (place > 0) t = string::f("Stems: %d before it   (click: give up)", place), go = [=] { bench().giveUp(piece, StemsBench::STEMS); };
		else if (m == StemsBench::NONE) t = "Stems: voice, drums, bass, rest…", go = [=] { modelMenu(createMenu(), piece); };
		else if (m == StemsBench::COMING) done = bench().coming(), t = string::f("The model comes from Deezer: %d of 146 MB", int(done * 146.3f)), go = [=] { modelMenu(createMenu(), piece); };
		else if (m == StemsBench::MAKING) t = "The model is made ready…", go = nullptr;
		const bool lit = go && over(r);
		(void) f;
		kit::box(vg, r, hex(lit ? kHover : kGround), 4.f);
		if (done >= 0.f) kit::box(vg, Rect(r.pos, Vec(std::max(4.f, r.size.x * done), r.size.y)), alpha(kHue[d], 0.4f), 4.f);
		text(vg, r.getCenter().x, r.getCenter().y + 0.5f, t, 11.5f, hex(go ? kText : kFaint), NVG_ALIGN_CENTER, false, r.size.x - 10.f);
		words["STEMS" + L] = r;
		if (go) zone(r, go);
	}
	void cueMenu(int d, int n) {
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("Cue %d", n + 1)));
		if (!v.deck[d].cueOn[n]) return void(menu->addChild(createMenuItem("Keep this place", "", [=] { s->ask(A_HOT, d, 0.0, n); })));
		ui::TextField* name = new Field;
		name->box.size = Vec(180, 26), name->placeholder = "Its name";
		const uint64_t piece = v.deck[d].id;
		if (const Facts* f = lib().get(piece)) name->text = f->cue[n].name;
		static_cast<Field*>(name)->enter = [=] {
			if (const Facts* f = v.deck[d].id == piece ? lib().get(piece) : nullptr) {
				Cue c = f->cue[n];
				if (!c.used) c.used = true, c.at = v.deck[d].cueAt[n], c.len = v.deck[d].cueLen[n], c.colour = v.deck[d].colour[n];
				c.name = name->text.substr(0, 15);
				lib().setCue(piece, n, c);
			}
			menu->getAncestorOfType<ui::MenuOverlay>()->requestDelete();
		};
		menu->addChild(name);
		menu->addChild(createMenuItem("Take it away", "Delete + its pad on the Push", [=] { s->ask(A_HOT_CLEAR, d, 0.0, n); }));
	}
	/// What the tab chosen shows, on a deck drawn tall.
	void more(Rect r, int d, const Facts* f) {
		const DeckView& k = v.deck[d];
		const std::string L = std::string(" ") + kLetter[d];
		const float cw = (r.size.x + 4.f) / 8.f, bh = std::min(26.f, r.size.y);
		auto cell = [&](float n, float wide = 1.f) { return Rect(Vec(r.pos.x + n * cw, r.pos.y), Vec(cw * wide - 4.f, bh)); };
		char t[24];
		if (tab[d] == 0) {
			for (int n = 0; n < 7; n++) {
				stepText(kSizeSteps, n, t, sizeof(t));
				hold(cell(float(n)), t, false, [=](bool on) { s->ask(A_ROLL, d, on ? 1.0 : 0.0, n); }, kHue[d], k.loaded, 12.f, std::string("ROLL ") + t + L);
			}
			hold(cell(7), "back", false, [=](bool on) { s->ask(A_CENSOR, d, on ? 1.0 : 0.0); }, hex(kRed), k.loaded, 12.f, "REVERSE" + L);
		}
		else if (tab[d] == 1) {
			const core::InsertState x = s->fx[d].shown.read();
			const int e = x.editFx();
			const core::InsertSpec& spec = core::insertSpec(e);
			auto to = [=](int slot, float a) { s->fxAsks.push({int8_t(d), int8_t(slot), a}); };
			list(cell(0, 2), e == core::IFX_NONE ? "Choose an effect" : spec.longName, [=](ui::Menu* g) {
				facade::insertMenuWith(g, "The effect of the deck, after its volume", [=] { return e; }, [=](int n) { to(-3, float(n)); });
			}, true, "EFFECT OF" + L);
			if (e == core::IFX_NONE) return;
			auto dose = [&](Rect b, float a, float home, const std::string& name, const std::string& say, std::function<void(float)> f) {
				kit::box(vg, b, hex(kGround), 4.f);
				kit::box(vg, Rect(b.pos.plus(Vec(2, 2)), Vec((b.size.x - 4.f) * math::clamp(a, 0.f, 1.f), b.size.y - 4.f)), alpha(kHue[d], 0.55f), 3.f);
				text(vg, b.getCenter().x, b.getCenter().y, over(b) || held.r.contains(b.getCenter()) ? say : name, 11.5f, hex(kText), NVG_ALIGN_CENTER, false, b.size.x - 4.f);
				turns(zone(b), a, home, std::move(f), false, b.size.x);
			};
			dose(cell(2), x.editMix(), 1.f, "Mix", string::f("%d %%", int(x.editMix() * 100.f + 0.5f)), [=](float a) { to(-2, a); });
			int c = 3;
			for (int8_t slot : spec.main) {
				if (slot < 0 || c > 7) continue;
				const core::InsertParam& p = spec.p[slot];
				const float a = x.p[e][slot], most = p.steps > 1 ? float(p.steps - 1) : 1.f;
				core::insertValueText(e, slot, a, t, sizeof(t));
				dose(cell(float(c++)), a / most, p.def / most, p.name, t, [=](float n) { to(slot, p.steps > 1 ? std::round(n * most) : n); });
			}
		}
		else if (tab[d] == 2) {
			const float shift = at(deckParam(d, D_KEY));
			btn(cell(0, 1.5f), "KEY LOCK", on(d, D_KEYLOCK), [=] { flip(deckParam(d, D_KEYLOCK)); }, kHue[d], true, 11.5f, "KEY LOCK" + L);
			btn(cell(1.5f, 0.6f), "–", false, [=] { set(deckParam(d, D_KEY), std::round(shift) - 1.f); }, kHue[d], shift > -12.f, 14.f, "LOWER" + L);
			text(vg, cell(2.1f, 1.f).getCenter().x, r.pos.y + bh / 2, string::f("%+.0f", shift), 14.f, hex(kText), NVG_ALIGN_CENTER, true);
			btn(cell(3.1f, 0.6f), "+", false, [=] { set(deckParam(d, D_KEY), std::round(shift) + 1.f); }, kHue[d], shift < 12.f, 14.f, "HIGHER" + L);
			// the smallest shift that makes it mix with the deck that leads
			const Facts* o = nullptr;
			for (int n = 0; n < kDecks && !o; n++) if (n != d && v.deck[n].playing && s->piece[n].id) o = lib().get(s->piece[n].id);
			const bool can = o && f && o->key >= 0 && f->key >= 0;
			btn(cell(3.9f, 2.1f), "MATCH KEY", false, [=] {
				int best = 0, score = -100;
				for (int a = -6; a <= 6; a++) {
					const int key = f->key < 12 ? (f->key + a + 24) % 12 : 12 + (f->key - 12 + a + 24) % 12;
					const int points = keysMix(key, o->key) * 10 - std::abs(a) * 4;
					if (points > score) score = points, best = a;
				}
				s->ask(A_KEY_MATCH, d, best);
			}, kHue[d], can, 11.5f, "MATCH KEY" + L);
			btn(cell(6, 2), "AS IT IS", false, [=] { set(deckParam(d, D_KEY), 0.f); }, kHue[d], shift != 0.f, 11.5f, "AS IT IS" + L);
		}
		else {
			btn(cell(0, 2), "BAR HERE", false, [=] { s->ask(A_TAP_GRID, d); }, kHue[d], k.loaded, 11.5f, "BAR HERE" + L);
			btn(cell(2), "‹", false, [=] { s->ask(A_GRID_MOVE, d, -0.002); }, kHue[d], k.loaded, 15.f, "GRID BACK" + L);
			btn(cell(3), "›", false, [=] { s->ask(A_GRID_MOVE, d, 0.002); }, kHue[d], k.loaded, 15.f, "GRID ON" + L);
			btn(cell(4), "÷ 2", false, [=] { s->ask(A_GRID_BPM, d, k.grid.bpm / 2.0); }, kHue[d], k.loaded, 12.f, "GRID HALF" + L);
			btn(cell(5), "× 2", false, [=] { s->ask(A_GRID_BPM, d, k.grid.bpm * 2.0); }, kHue[d], k.loaded, 12.f, "GRID TWICE" + L);
			btn(cell(6), "–", false, [=] { s->ask(A_GRID_BPM, d, k.grid.bpm - 0.01); }, kHue[d], k.loaded, 14.f, "GRID SLOWER" + L);
			btn(cell(7), "+", false, [=] { s->ask(A_GRID_BPM, d, k.grid.bpm + 0.01); }, kHue[d], k.loaded, 14.f, "GRID FASTER" + L);
		}
	}

	// --- the mixer ---------------------------------------------------------------------------------
	void say_(int p, char* t, size_t n) const { const int d = deckOf(p); valueText(p, m->params[p].getValue(), d >= 0 ? float(kRanges[math::clamp(int(at(deckParam(d, D_RANGE)) + 0.5f), 0, 3)]) : 1.f, t, n); }
	void strip(Rect r, int d) {  // 4: the session
		const bool ses = d == kSession;
		const NVGcolor hue = ses ? hex(kText) : kHue[d];
		const std::string L = ses ? " S" : std::string(" ") + kLetter[d];
		auto P = [&](int deckP, int sesP) { return ses ? sessionParam(sesP) : deckParam(d, deckP); };
		kit::box(vg, r, hex(kPanel), 6.f);
		const struct { int p; const char* name; int kill; } k[5] = {{P(D_TRIM, S_TRIM), "Gain", -1}, {P(D_HIGH, S_HIGH), "High", D_KHIGH}, {P(D_MID, S_MID), "Mid", D_KMID}, {P(D_LOW, S_LOW), "Low", D_KLOW}, {P(D_FILTER, S_FILTER), "Filter", -1}};
		const float top = r.pos.y + 34.f, gap = (r.size.y - 34.f - 26.f) / 5.f, rad = math::clamp(gap / 2.f - 8.f, 8.f, 13.f);
		const bool tight = gap < 32.f;  // no room for a name under each: it goes to the left, its value takes the place of the letter of the deck
		const float side = r.size.x < 84.f ? 14.f : 34.f, cx = r.pos.x + (tight ? side + 4.f + rad : r.size.x * 0.34f);
		std::string touched;
		for (int n = 0; n < 5; n++) {
			const ParamDef& a = def(k[n].p);
			char t[24];
			say_(k[n].p, t, sizeof(t));
			const bool dead = !ses && k[n].kill >= 0 && on(d, k[n].kill);
			const Vec c(cx, top + n * gap);
			knob(c, rad, (at(k[n].p) - a.min) / (a.max - a.min), (a.def - a.min) / (a.max - a.min), tight ? "" : dead ? "OUT" : k[n].name, tight ? "" : t, dead ? hex(kRed) : hue,
			     [=, lo = a.min, hi = a.max, p = k[n].p](float x) { set(p, lo + x * (hi - lo)); }, k[n].name + L);
			if (!ses && k[n].kill >= 0) zones.back().menu = [=, q = deckParam(d, k[n].kill)] { flip(q); };
			if (dead) nvgBeginPath(vg), nvgCircle(vg, c.x, c.y, 3.f), nvgFillColor(vg, hex(kRed)), nvgFill(vg);
			if (!tight) continue;
			const bool now = holding ? held.r.contains(c) : over(Rect(Vec(r.pos.x, c.y - gap / 2.f), Vec(side + 8.f + 2.f * rad, gap)));
			if (now) touched = dead ? "OUT" : t;
			text(vg, r.pos.x + side, c.y, side < 20.f ? std::string(1, k[n].name[0]) : std::string(k[n].name), 11.f, hex(dead ? kRed : now ? kText : kDim), NVG_ALIGN_RIGHT);
		}
		if (!touched.empty()) text(vg, r.getCenter().x, r.pos.y + 11.f, touched, 12.f, hex(kText), NVG_ALIGN_CENTER, true, r.size.x - 6.f);
		else text(vg, r.getCenter().x, r.pos.y + 11.f, ses ? "SESSION" : kLetter[d], ses ? 11.f : 15.f, hue, NVG_ALIGN_CENTER, true);
		// the fader and what goes out
		const int fp = P(D_FADER, S_FADER);
		const Rect g(Vec(r.getRight() - r.size.x * 0.34f, r.pos.y + 22.f), Vec(r.size.x * 0.28f, r.size.y - 22.f - 28.f));
		const float peak = ses ? v.sessionPeak : v.deck[d].peak * 10.f, hy = meterPos(peak) * (g.size.y - 6.f), fy = g.getBottom() - at(fp) * g.size.y;
		kit::box(vg, g, hex(kGround), 3.f);
		kit::box(vg, Rect(Vec(g.pos.x + 3.f, g.getBottom() - 3.f - hy), Vec(g.size.x - 6.f, hy)), alpha(meterColor(peak), 0.8f), 1.f);
		kit::box(vg, Rect(Vec(g.pos.x - 2.f, fy - 5.f), Vec(g.size.x + 4.f, 10.f)), hex(kText), 3.f);
		words["VOLUME" + L] = g;
		turns(zone(Rect(g.pos.minus(Vec(3, 6)), g.size.plus(Vec(6, 12)))), at(fp), 1.f, [=](float x) { set(fp, x); }, true, g.size.y);
		// the headphones, the side of the crossfader
		const int cp = P(D_CUE, S_CUE), sp = P(D_SIDE, S_SIDE), sd = math::clamp(int(at(sp) + 0.5f), 0, 2);
		const float by = r.getBottom() - 23.f, half = r.size.x / 2.f - 5.f;
		const Rect hb(Vec(r.pos.x + 4.f, by), Vec(half, 19));
		btn(hb, "", at(cp) > 0.5f, [=] { flip(cp); }, hex(0x5AB8F0), true, 11.f, "PHONES" + L);
		const NVGcolor hc = at(cp) > 0.5f ? hex(kGround) : hex(kDim);
		nvgBeginPath(vg), nvgArc(vg, hb.getCenter().x, hb.getCenter().y + 2.f, 5.f, M_PI, 2.f * M_PI, NVG_CW), nvgStrokeWidth(vg, 1.5f), nvgStrokeColor(vg, hc), nvgStroke(vg);
		for (float o : {-5.f, 5.f}) kit::box(vg, Rect(hb.getCenter().plus(Vec(o - 1.5f, 1.f)), Vec(3, 5)), hc, 1.f);
		static const char* const sides[3] = {"‹ A", "·", "B ›"};
		btn(Rect(Vec(r.pos.x + 6.f + half, by), Vec(half, 19)), sides[sd], sd != 1, [=] { set(sp, float((sd + 1) % 3)); }, hex(kFaint), true, 11.f, "SIDE" + L);
	}
	void mixer(Rect r) {
		std::vector<int> order = decks == 4 ? std::vector<int>{2, 0, kSession, 1, 3} : std::vector<int>{0, kSession, 1};
		const float wide = (r.size.x + 4.f) / order.size();
		for (size_t n = 0; n < order.size(); n++) strip(Rect(Vec(r.pos.x + n * wide, r.pos.y), Vec(wide - 4.f, r.size.y - 30.f)), order[n]);
		const Rect x(Vec(r.pos.x, r.getBottom() - 24.f), Vec(r.size.x, 24));
		const float a = at(globalParam(G_XFADE)), px = x.pos.x + 14.f + a * (x.size.x - 28.f);
		kit::box(vg, x, hex(kGround), 5.f);
		kit::box(vg, Rect(Vec(x.getCenter().x - 0.5f, x.pos.y + 4.f), Vec(1, 16)), hex(kFaint), 0.f);
		kit::box(vg, Rect(Vec(px - 8.f, x.pos.y + 1.f), Vec(16, 22)), hex(kText), 3.f);
		kit::box(vg, Rect(Vec(px - 0.5f, x.pos.y + 4.f), Vec(1, 16)), hex(kGround), 0.f);
		words["CROSSFADER"] = x;
		Zone& z = zone(x);
		turns(z, a, 0.5f, [=](float n) { set(globalParam(G_XFADE), n); }, false, x.size.x - 28.f);
		z.menu = [=] {
			ui::Menu* g = createMenu();
			g->addChild(createMenuLabel("The crossfader"));
			for (int c = 0; c < 3; c++) g->addChild(createMenuItem(kCurves[c], CHECKMARK(std::fabs(at(globalParam(G_CURVE)) - c * 0.5f) < 0.2f), [=] { set(globalParam(G_CURVE), c * 0.5f); }));
		};
	}

	// --- the top -------------------------------------------------------------------------------------
	void pickOf(Rect r, const std::string& label, int p, const std::vector<std::string>& names, const std::string& word) {
		const int now = math::clamp(int(at(p) + 0.5f), 0, int(names.size()) - 1);
		list(r, label + names[now], [=](ui::Menu* g) {
			for (size_t n = 0; n < names.size(); n++) g->addChild(createMenuItem(names[n], CHECKMARK(int(n) == now), [=] { set(p, float(n)); }));
		}, true, word);
	}
	void controllerMenu() {
		ui::Menu* g = createMenu();
		const auto seen = dj::seen();
		if (seen.empty()) g->addChild(createMenuLabel("No DJ controller found. Plug one in: it is known by its name"));
		auto model = [=](ui::Menu* c, const std::string& port) {
			c->addChild(createMenuItem("By its name", "", [=] { dj::choose(port, ""); }));
			c->addChild(createMenuItem("Not a DJ controller", "", [=] { dj::choose(port, "-"); }));
			std::map<std::string, std::vector<std::string>> by;
			for (const std::string& n : dj::models()) by[n.substr(0, n.find(' '))].push_back(n);
			for (auto& b : by)
				c->addChild(createSubmenuItem(b.first, "", [=, all = b.second](ui::Menu* e) {
					for (const std::string& n : all) e->addChild(createMenuItem(n, "", [=] { dj::choose(port, n); }));
				}));
		};
		for (const dj::Seen& a : seen) {
			const std::string port = a.port;
			g->addChild(createSubmenuItem(port, a.open ? a.model.empty() ? "taught" : a.model : "used by another program", [=](ui::Menu* c) {
				c->addChild(createSubmenuItem("Which one it is", "", [=](ui::Menu* e) { model(e, port); }));
				c->addChild(createCheckMenuItem("Its tempo faders go the other way", "", [=] { return dj::flipped(port); }, [=] { dj::flip(port); }));
				c->addChild(createMenuItem("Forget what I taught it", "", [=] { dj::forget(port); }));
			}));
		}
		if (engine::Module* c = H().core ? H().core->m : nullptr)
			if (const appcore::Xl x = appcore::xl(c); x.state == appcore::Xl::FOUND)
				g->addChild(createCheckMenuItem("Launch Control XL: the mixer of the decks", "", [=] { return x.mode == 8; }, [=] { appcore::xlMode(c, x.mode == 8 ? 0 : 8); }));
		g->addChild(createSubmenuItem("Teach a control of any MIDI controller", "", [=](ui::Menu* c) {
			auto acts = [=](ui::Menu* e, int deck) {
				const auto& w = dj::words();
				for (int n = 0; n < int(w.size()); n++) {
					const std::string k = w[n].key;
					const bool none = k == "loadfree" || k == "next" || k == "previous" || k == "list" || k == "xfade" || k == "phonesmix" || k == "phoneslevel" || k == "master";
					if (none != (deck == 0)) continue;
					auto go = [=](int arg) { dj::learn(n, deck, arg), say("Touch the control: " + std::string(dj::words()[n].name)); };
					if (k == "jump") {
						e->addChild(createMenuItem("4 beats on", "", [=] { go(8); })), e->addChild(createMenuItem("4 beats back", "", [=] { go(-8); }));
					}
					else if (w[n].args) e->addChild(createSubmenuItem(w[n].name, "", [=, most = w[n].args](ui::Menu* s) {
						for (int a = 1; a <= most; a++) {
							char t[16];
							if (most == kSizeCount) stepText(kSizeSteps, a - 1, t, sizeof(t));
							else std::snprintf(t, sizeof(t), "%d", a);
							s->addChild(createMenuItem(t, "", [=] { go(a); }));
						}
					}));
					else e->addChild(createMenuItem(w[n].name, "", [=] { go(0); }));
				}
			};
			for (int d = 0; d < kDecks; d++) c->addChild(createSubmenuItem(string::f("Deck %s", kLetter[d]), "", [=](ui::Menu* e) { acts(e, d + 1); }));
			c->addChild(createSubmenuItem("The table, the list", "", [=](ui::Menu* e) { acts(e, 0); }));
		}));
	}
	void top(Rect r) {
		float x = r.pos.x + 8.f;
		const float y = r.pos.y + 4.f;
		auto next = [&](float w) { const Rect b(Vec(x, y), Vec(w, 24)); x += w + 5.f; return b; };
		text(vg, x, y + 12.f, v.alive || v.session ? string::f("%.2f", v.bpm) : "–", 20.f, hex(kText), NVG_ALIGN_LEFT, true), x += 66.f;
		const int beat = v.alive ? ((int(std::floor(v.beat)) % 4) + 4) % 4 : -1;
		for (int n = 0; n < 4; n++) kit::box(vg, Rect(Vec(x + n * 13.f, y + 7.f), Vec(10, 10)), n == beat ? hex(n ? kText : kRed) : hex(kRaised), 2.f);
		x += 58.f;
		const std::string who = v.session ? "the session leads" : v.leader >= 0 ? string::f("deck %s leads", kLetter[v.leader]) : "nothing plays";
		const bool room = r.size.x > 1230.f;  // else the headphones come first: the deck that leads has its frame lit
		if (room) text(vg, x, y + 12.f, who, 12.f, hex(kDim)), x += 104.f;
		btn(next(room ? 120.f : 88.f), v.session ? "Session plays" : room ? "Start the session" : "Start session", v.session, [=] { s->ask(A_SESSION_BAR, 0); }, hex(kGreen), !v.session, 12.f, "START THE SESSION");
		pickOf(next(136), "Tempo: ", globalParam(G_LEAD), {"the session", "the deck"}, "WHO LEADS");
		pickOf(next(112), "Start: ", globalParam(G_PLAYAT), {"at once", "on the beat", "on the bar"}, "START AT");
		btn(next(76), "Auto gain", at(globalParam(G_AUTOGAIN)) > 0.5f, [=] { flip(globalParam(G_AUTOGAIN)); }, hex(kFaint), true, 12.f, "AUTO GAIN");
		btn(next(60), decks == 4 ? "4 decks" : "2 decks", decks == 4, [=] { decks = decks == 4 ? 2 : 4; }, hex(kFaint), true, 12.f, "DECKS");
		{
			const auto seen = dj::seen();
			const bool on = !seen.empty() && seen[0].open;
			btn(next(on ? 128 : 84), dj::learning() ? "Touch it now" : on ? seen[0].port : "Controller", dj::learning() || on, [=] { dj::learning() ? dj::learn(-1, 0, 0) : controllerMenu(); }, hex(dj::learning() ? kAccent : kGreen), true, 12.f, "CONTROLLER");
		}
		// the headphones, the level: to the right
		float rx = r.getRight() - 10.f;
		auto small = [&](int p, const char* name, const char* word) {
			const ParamDef& a = def(p);
			char t[24];
			say_(p, t, sizeof(t));
			const Rect b(Vec(rx - 84.f, y + 2.f), Vec(84, 20));
			const float f = (at(p) - a.min) / (a.max - a.min);
			if (b.pos.x < x + 4.f) return;
			kit::box(vg, b, hex(kGround), 4.f), kit::box(vg, Rect(b.pos.plus(Vec(2, 2)), Vec(80.f * f, 16)), hex(kFaint, 0.6f), 3.f);
			text(vg, b.getCenter().x, b.getCenter().y, over(b) ? t : name, 11.f, hex(kText), NVG_ALIGN_CENTER);
			words[word] = b;
			turns(zone(b), f, (a.def - a.min) / (a.max - a.min), [=, lo = a.min, hi = a.max](float n) { set(p, lo + n * (hi - lo)); }, false, 80.f);
			rx -= 89.f;
		};
		small(globalParam(G_MASTER), "Level", "LEVEL");
		small(globalParam(G_CUELEVEL), "Headphones", "HEADPHONES");
		small(globalParam(G_CUEMIX), "Cue / mix", "CUE MIX");
	}

	// --- the files -----------------------------------------------------------------------------------
	void read() {
		const double now = system::getTime();
		const std::string t = words_->getText();
		const bool typed = t != asked;
		int lead = v.leader;
		for (int d = 0; d < kDecks && lead < 0; d++) if (v.deck[d].playing) lead = d;
		const uint64_t with = lead >= 0 ? s->piece[lead].id : 0;
		const int tempo = v.alive ? int(std::lround(v.bpm)) : 0;
		const bool other = q.sort == Sort::MATCH && (with != mixedWith || tempo != mixedAt);
		if (!typed && ((edition == lib().edition() && !other) || now < readAt)) return;
		if (typed && !t.empty()) sought();
		mixedWith = with, mixedAt = tempo;
		asked = t, edition = lib().edition(), readAt = now + 0.5;
		q.words = t;
		if (q.sort == Sort::MATCH) {
			q.bpm = v.alive ? float(v.bpm) : 0.f, q.key = -1, q.energy = 0.f;
			if (const Facts* f = with ? lib().get(with) : nullptr) q.key = f->key, q.energy = f->energy;
		}
		rows = lib().search(q);
	}
	void show(int n) { scroll = math::clamp(scroll, (n + 1) * kRow - tall, n * kRow); }
	void again() { edition = ~0u, readAt = 0.0; }
	void look(const std::function<void(Search&)>& f) { f(q), scroll = 0.f, again(); }
	/// The genres of the files; one is chosen: its word in the search.
	void genreMenu() {
		ui::Menu* g = createMenu();
		const std::vector<std::string> all = lib().genres();
		if (all.empty()) g->addChild(createMenuLabel("No file says its genre"));
		else g->addChild(createMenuItem("All of them", "", [=] { withGenre(""); }));
		for (const std::string& n : all) g->addChild(createMenuItem(n, "", [=] { withGenre(n); }));
	}
	void withGenre(const std::string& n) {
		std::string t = words_->getText();
		if (const size_t a = t.find("genre:\""); a != std::string::npos) {  // the one before gives its place
			const size_t e = t.find('"', a + 7);
			t.erase(a, e == std::string::npos ? e : e + 1 - a);
		}
		t = string::trim(t);
		if (!n.empty()) t += (t.empty() ? "" : " ") + std::string("genre:\"") + n + "\"";
		words_->setText(t);
		look([](Search& a) { if (a.sort == Sort::MATCH) a.onlyMatch = true; });
	}
	void addFolder() {
		char* p = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
		if (!p) return;
		lib().addFolder(p);
		std::free(p);
	}
	void listsMenu(ui::Menu* c, uint64_t t) {
		for (const Playlist& p : lib().playlists()) if (!p.isSmart) c->addChild(createMenuItem(p.name, "", [=, l = p.id] { lib().putIn(l, t), again(); }));
		c->addChild(createMenuItem("A new list", "", [=] { lib().putIn(lib().newPlaylist("New list"), t), again(); }));
	}
	void outOfList(uint64_t t) {
		for (const Playlist& p : lib().playlists())
			if (p.id == q.list)
				for (size_t n = 0; n < p.tracks.size(); n++)
					if (p.tracks[n] == t) return lib().takeOut(p.id, int(n)), again();
	}
	void keysMenu(ui::Menu* c, uint64_t t, int now) {
		for (int hour = 1; hour <= 12; hour++)
			for (int ring = 1; ring >= 0; ring--)
				for (int k = 0; k < 24; k++)
					if (wheelHour(k) == hour && wheelMinor(k) == (ring == 1)) c->addChild(createMenuItem(wheelName(k) + "  " + keyName(k), CHECKMARK(k == now), [=] { lib().setKey(t, k), again(); }));
	}
	void tempoTimes(uint64_t t, double by) {
		const Facts* f = lib().get(t);
		if (!f || !f->grid.ok()) return;
		Grid n = f->grid;
		n.bpm *= by, n.byHand = true, lib().setGrid(t, n), again();
	}
	void writeList(uint64_t l, const std::string& was) {
		std::string name = was;
		for (char& c : name) if (uint8_t(c) < 32 || std::strchr("\\/:*?\"<>|", c)) c = '-';
		const std::string to = system::join(asset::user("Confluence"), name + ".m3u8"), done = lib().exportM3u(l, to);
		const bool ok = !done.empty() && done[0] >= '0' && done[0] <= '9';  // "12 tracks written", or what went wrong
		say(ok ? done + ": " + to : done, !ok);
	}
	void importList() {
		osdialog_filters* f = osdialog_filters_parse("Traktor, rekordbox or a list:nml,xml,m3u,m3u8");
		char* p = osdialog_file(OSDIALOG_OPEN, nullptr, nullptr, f);
		osdialog_filters_free(f);
		if (p) say(lib().import(p)), again(), std::free(p);
	}
	void newList() { const uint64_t l = lib().newPlaylist("New list"); look([=](Search& a) { a = Search(), a.list = l; }); }
	void rowMenu(uint64_t t) {
		const Facts* f = lib().get(t);
		if (!f) return;
		ui::Menu* g = createMenu();
		g->addChild(createMenuLabel(f->shown()));
		for (int d = 0; d < decks; d++) g->addChild(createMenuItem(string::f("On deck %s", kLetter[d]), "", [=] { put(id, d, t); }, v.deck[d].playing));
		g->addChild(new ui::MenuSeparator);
		g->addChild(createSubmenuItem("Stars", f->rating ? string::f("%d", f->rating) : "", [=, now = f->rating](ui::Menu* c) {
			for (int n = 0; n <= 5; n++) c->addChild(createMenuItem(n ? string::f("%d", n) : "None", CHECKMARK(n == now), [=] { lib().setRating(t, n), again(); }));
		}));
		g->addChild(createSubmenuItem("Put in a list", "", [=](ui::Menu* c) { listsMenu(c, t); }));
		if (q.list) g->addChild(createMenuItem("Take it out of this list", "", [=] { outOfList(t); }));
		g->addChild(createSubmenuItem("Key", f->key >= 0 ? wheelName(f->key) + "  " + keyName(f->key) : "", [=, now = f->key](ui::Menu* c) { keysMenu(c, t, now); }));
		if (f->grid.ok()) {
			g->addChild(createMenuItem("Its tempo is twice that", string::f("%.2f", f->grid.bpm * 2.0), [=] { tempoTimes(t, 2.0); }));
			g->addChild(createMenuItem("Its tempo is half that", string::f("%.2f", f->grid.bpm / 2.0), [=] { tempoTimes(t, 0.5); }));
		}
		g->addChild(new ui::MenuSeparator);
		if (bench().has(t)) g->addChild(createMenuItem("Throw its stems away (they can be made again)", "", [=] { bench().forget(t); }));
		else if (bench().place(t) >= 0) g->addChild(createMenuItem("Do not take it apart", "", [=] { bench().giveUp(t, StemsBench::STEMS); }));
		else if (bench().model() == StemsBench::NONE) g->addChild(createSubmenuItem("Take it apart (stems)", "", [=](ui::Menu* c) { modelMenu(c, t); }));
		else g->addChild(createMenuItem("Take it apart (stems)", "voice, drums, bass, rest", [=] { takeApart(t, false); }));
		g->addChild(createSubmenuItem("Its notes, as MIDI", "", [=, m = id](ui::Menu* c) { notesMenu(c, m, t, -1); }));
		g->addChild(new ui::MenuSeparator);
		g->addChild(createMenuItem("Listen to it again (tempo, key, picture)", "", [=] { lib().analyseAgain(t); }));
		g->addChild(createMenuItem("Show the file", "", [p = system::getDirectory(f->path)] { system::openDirectory(p); }));
	}
	// --- the tabs under the decks: what a right click had alone -----------------------------------------
	/// A word of a tab not shown (tests/pages/decks.txt, the help): the tab it is on.
	static int tabOf(const std::string& w) {
		static const struct { const char* begins; int tab; } to[] = {{"FILE ON ", 1}, {"STAR ", 1}, {"Put in a list", 1}, {"Out of this list", 1}, {"KEY OF THE FILE", 1}, {"Tempo ", 1}, {"Listen to it", 1}, {"Show the file", 1}, {"STEMS OF", 1}, {"NOTES OF", 1},
			{"LISTS ", 2}, {"NAME OF", 2}, {"DELETE THE", 2}, {"LEAVE THE", 2}, {"Write it as", 2}, {"Look ", 2}, {"MARK ", 3}, {"DECK ", 4}, {"RANGE ", 4}, {"JUMP SIZE", 4}, {"CUT ", 4}, {"ONLY ", 4}, {"SAME PIECE", 4}, {"TAKE OFF", 4}, {"Filter reso", 4}, {"Motor ", 4},
			{"MIX ", 5}, {kCurves[0], 5}, {kCurves[1], 5}, {kCurves[2], 5}, {"Everything", 0}, {"What mixes", 0}, {"Genres", 0}, {"+ ", 0}, {"ROW ", 0}};
		for (const auto& t : to) if (!w.compare(0, std::strlen(t.begins), t.begins)) return t.tab;
		return -1;
	}
	bool elsewhere(const char* word, Rect& out, bool go) override {
		const int t = s && !thin ? tabOf(word) : -1;
		if (t < 0 || t == below) return false;
		static const char* const names[6] = {"TAB FILES", "TAB THIS FILE", "TAB LISTS", "TAB MARKERS", "TAB DECKS", "TAB MIX"};
		const bool there = spot(names[t], out);
		if (go) below = t;
		return there;
	}
	static constexpr float kTabW = 92.f;
	void tabsOf(Rect r) {
		static const char* const names[6] = {"FILES", "THIS FILE", "LISTS", "MARKERS", "DECKS", "MIX"};
		const float th = math::clamp((r.size.y + 3.f) / 6.f, 15.f, 30.f);
		for (int n = 0; n < 6; n++) btn(Rect(Vec(r.pos.x, r.pos.y + n * th), Vec(r.size.x, th - 3.f)), names[n], below == n, [=] { below = n; }, hex(0x5AA8F0), true, 12.f, std::string("TAB ") + names[n]);
	}
	/// Rows of buttons, one after the other; a row too long goes on under itself.
	struct Rows {
		Rect r;
		float x, y, h = 24.f;
		Rows(Rect all) : r(all), x(all.pos.x), y(all.pos.y) {}
		Rect next(float w) {
			if (x > r.pos.x && x + w > r.getRight()) line();
			const Rect b(Vec(x, y), Vec(w, h));
			return x += w + 5.f, b;
		}
		void line() { x = r.pos.x, y += h + 5.f; }
	};
	void label(Rows& a, float w, const std::string& t, NVGcolor c, bool bold = false, float size = 12.5f) {
		const Rect b = a.next(w);
		text(vg, b.pos.x + 2.f, b.getCenter().y, t, size, c, NVG_ALIGN_LEFT, bold, w - 4.f);
	}
	/// A setting as a bar: its name and what it says. Dragged sideways; twice: as it was.
	void slide(Rect b, int p, const std::string& name, NVGcolor c, const std::string& word) {
		const ParamDef& e = def(p);
		char t[24];
		say_(p, t, sizeof(t));
		const float f = (at(p) - e.min) / (e.max - e.min);
		const bool on = over(b) || (holding && held.r.contains(b.getCenter()));
		kit::box(vg, b, hex(kGround), 4.f), kit::box(vg, Rect(b.pos.plus(Vec(2, 2)), Vec((b.size.x - 4.f) * f, b.size.y - 4.f)), alpha(c, 0.5f), 3.f);
		text(vg, b.getCenter().x, b.getCenter().y, b.size.x > 120.f ? name + "  " + t : on ? std::string(t) : name, 11.5f, hex(kText), NVG_ALIGN_CENTER, false, b.size.x - 4.f);
		words[word] = b;
		turns(zone(b), f, (e.def - e.min) / (e.max - e.min), [=, lo = e.min, hi = e.max](float n) { set(p, lo + n * (hi - lo)); }, false, b.size.x);
	}
	void thisFile(Rect r) {
		uint64_t t = chosen_;
		for (int d = 0; d < kDecks && !t; d++) t = s->piece[d].id;
		const Facts* f = t ? lib().get(t) : nullptr;
		if (!f) return text(vg, r.getCenter().x, r.getCenter().y, "Choose a piece in FILES, or put one on a deck", 13.f, hex(kDim), NVG_ALIGN_CENTER);
		Rows a(r);
		label(a, std::min(320.f, r.size.x * 0.4f), f->shown(), hex(kText), true, 14.f);
		label(a, 62.f, f->grid.ok() ? string::f("%.2f", f->grid.bpm) : "no grid", hex(kText));
		for (int d = 0; d < decks; d++) btn(a.next(58.f), string::f("On %s", kLetter[d]), s->piece[d].id == t, [=] { put(id, d, t); }, kHue[d], !v.deck[d].playing, 12.f, string::f("FILE ON %s", kLetter[d]));
		const Rect st = a.next(5 * 18.f + 6.f);
		for (int n = 1; n <= 5; n++) {
			const Vec c(st.pos.x + 3.f + (n - 0.5f) * 18.f, st.getCenter().y);
			const Rect b(c.minus(Vec(9, 12)), Vec(18, 24));
			nvgBeginPath(vg), nvgCircle(vg, c.x, c.y, 5.f);
			if (n <= f->rating) nvgFillColor(vg, hex(0x5AA8F0)), nvgFill(vg);
			else nvgStrokeWidth(vg, 1.3f), nvgStrokeColor(vg, hex(over(b) ? kText : kFaint)), nvgStroke(vg);
			words[string::f("STAR %d", n)] = b;
			zone(b, [=, was = f->rating] { lib().setRating(t, was == n ? 0 : n), again(); });
		}
		a.line();
		list(a.next(112.f), "Put in a list", [=](ui::Menu* g) { listsMenu(g, t); });
		if (q.list) btn(a.next(132.f), "Out of this list", false, [=] { outOfList(t); });
		list(a.next(112.f), "Key: " + (f->key >= 0 ? wheelName(f->key) : std::string("?")), [=, now = f->key](ui::Menu* g) { keysMenu(g, t, now); }, true, "KEY OF THE FILE");
		btn(a.next(84.f), "Tempo × 2", false, [=] { tempoTimes(t, 2.0); }, hex(kAccent), f->grid.ok());
		btn(a.next(84.f), "Tempo ÷ 2", false, [=] { tempoTimes(t, 0.5); }, hex(kAccent), f->grid.ok());
		btn(a.next(112.f), "Listen to it again", false, [=] { lib().analyseAgain(t); });
		btn(a.next(94.f), "Show the file", false, [p = system::getDirectory(f->path)] { system::openDirectory(p); });
		a.line();
		if (bench().has(t)) btn(a.next(150.f), "Throw its stems away", false, [=] { bench().forget(t); }, hex(kAccent), true, 12.f, "STEMS OF THE FILE");
		else if (bench().place(t) >= 0) btn(a.next(150.f), "Do not take it apart", true, [=] { bench().giveUp(t, StemsBench::STEMS); }, hex(kAccent), true, 12.f, "STEMS OF THE FILE");
		else if (bench().model() == StemsBench::NONE) list(a.next(150.f), "Take it apart (stems)", [=](ui::Menu* g) { modelMenu(g, t); }, true, "STEMS OF THE FILE");
		else btn(a.next(150.f), "Take it apart (stems)", false, [=] { takeApart(t, false); }, hex(kAccent), true, 12.f, "STEMS OF THE FILE");
		list(a.next(140.f), "Its notes, as MIDI", [=, m = id](ui::Menu* g) { notesMenu(g, m, t, -1); }, true, "NOTES OF THE FILE");
	}
	/// The folder or the list open in FILES, and every way in.
	void theLists(Rect r) {
		Rows a(r);
		const Playlist* l = nullptr;
		const std::vector<Playlist>& all = lib().playlists();
		for (const Playlist& p : all) if (q.list && p.id == q.list) l = &p;
		label(a, 200.f, l ? l->name : !q.folder.empty() ? system::getFilename(q.folder) : "Every file", hex(kText), true, 14.f);
		if (l) {
			list(a.next(100.f), "Its name", [=, i = l->id, was = l->name](ui::Menu* g) {
				Field* n = new Field;
				n->box.size = Vec(180, 26), n->text = was;
				n->enter = [=] { lib().renamePlaylist(i, n->text), again(), g->getAncestorOfType<ui::MenuOverlay>()->requestDelete(); };
				g->addChild(n);
			}, true, "NAME OF THE LIST");
			btn(a.next(120.f), "Write it as M3U8", false, [=, i = l->id, was = l->name] { writeList(i, was); });
			list(a.next(120.f), "Delete the list", [=, i = l->id](ui::Menu* g) {
				g->addChild(createMenuItem("Delete it (the files stay)", "", [=] { lib().deletePlaylist(i); if (q.list == i) q.list = 0; again(); }));
			}, true, "DELETE THE LIST");
		}
		else if (!q.folder.empty()) {
			btn(a.next(130.f), "Look for new files", false, [] { lib().rescan(); });
			list(a.next(140.f), "Leave this folder", [=, p = q.folder](ui::Menu* g) {
				g->addChild(createMenuItem("Leave it (nothing is deleted)", "", [=] { lib().removeFolder(p); if (q.folder == p) q.folder.clear(); again(); }));
			}, true, "LEAVE THE FOLDER");
		}
		a.line();
		btn(a.next(110.f), "Add a folder", false, [this] { addFolder(); }, hex(kAccent), true, 12.f, "LISTS ADD A FOLDER");
		btn(a.next(96.f), "A new list", false, [this] { newList(); }, hex(kAccent), true, 12.f, "LISTS NEW");
		btn(a.next(210.f), "From Traktor, rekordbox, M3U", false, [this] { importList(); }, hex(kAccent), true, 12.f, "LISTS IMPORT");
		btn(a.next(160.f), "Look at the folders again", false, [] { lib().rescan(); }, hex(kAccent), !lib().folders().empty());
	}
	/// The eight markers of each deck, wide: go there or keep the place, its name, take it away.
	void markers(Rect r) {
		const float hh = std::min(28.f, (r.size.y + 4.f) / decks), cw = (r.size.x - 24.f) / kCues;
		for (int d = 0; d < decks; d++) {
			const DeckView& k = v.deck[d];
			const Facts* f = k.id ? lib().get(k.id) : nullptr;
			const float y = r.pos.y + d * hh;
			text(vg, r.pos.x + 9.f, y + (hh - 4.f) / 2.f, kLetter[d], 15.f, kHue[d], NVG_ALIGN_CENTER, true);
			for (int n = 0; n < kCues; n++) {
				const Rect c(Vec(r.pos.x + 24.f + n * cw, y), Vec(cw - 4.f, hh - 4.f));
				const std::string L = string::f("%d %s", n + 1, kLetter[d]);
				if (!k.cueOn[n]) {
					btn(c, string::f("+ %d", n + 1), false, [=] { s->ask(A_HOT, d, 0.0, n); }, kHue[d], k.loaded, 12.f, "MARK " + L);
					continue;
				}
				const float end = c.size.x > 84.f ? 44.f : 22.f;
				const Rect go(c.pos, Vec(c.size.x - end, c.size.y));
				btn(go, f && !f->cue[n].name.empty() ? f->cue[n].name : string::f(k.cueLen[n] > 0.0 ? "%d loop" : "%d", n + 1), true, [=] { s->ask(A_HOT, d, 0.0, n); }, kCueHue[k.colour[n] & 7], true, 12.f, "MARK " + L).menu = [=] { cueMenu(d, n); };
				if (end > 30.f) btn(Rect(Vec(go.getRight() + 2.f, c.pos.y), Vec(20, c.size.y)), "…", false, [=] { cueMenu(d, n); }, kHue[d], true, 13.f, "MARK NAME " + L);
				btn(Rect(Vec(c.getRight() - 20.f, c.pos.y), Vec(20, c.size.y)), "×", false, [=] { s->ask(A_HOT_CLEAR, d, 0.0, n); }, hex(kRed), true, 14.f, "MARK AWAY " + L);
			}
		}
	}
	/// A line a deck: how it plays, what is cut, one part alone.
	void theDecks(Rect r) {
		const float hh = std::min(28.f, (r.size.y + 4.f) / decks), u = math::clamp((r.size.x - 24.f) / 1080.f, 0.6f, 1.25f);
		for (int d = 0; d < decks; d++) {
			const DeckView& k = v.deck[d];
			const std::string L = std::string(" ") + kLetter[d];
			float x = r.pos.x + 24.f;
			const float y = r.pos.y + d * hh;
			auto next = [&](float w, float gap = 4.f) { const Rect b(Vec(x, y), Vec(w * u, hh - 4.f)); x += w * u + gap; return b; };
			text(vg, r.pos.x + 9.f, y + (hh - 4.f) / 2.f, kLetter[d], 15.f, kHue[d], NVG_ALIGN_CENTER, true);
			const struct { int p; const char* name; float w; } how[3] = {{D_QUANT, "Quantize", 62.f}, {D_SLIP, "Slip", 42.f}, {D_KEYLOCK, "Key lock", 62.f}};
			for (const auto& h : how) btn(next(h.w), h.name, on(d, h.p), [=, p = deckParam(d, h.p)] { flip(p); }, kHue[d], true, 11.5f, std::string("DECK ") + h.name + L);
			const int range = math::clamp(int(at(deckParam(d, D_RANGE)) + 0.5f), 0, 3), jump = math::clamp(int(at(deckParam(d, D_JUMP)) + 0.5f), 0, kSizeCount - 1);
			list(next(92.f), string::f("Tempo ± %d %%", int(kRanges[range] * 100.0 + 0.5)), [=](ui::Menu* g) { rangeMenu(g, d); }, true, "RANGE" + L);
			char t[16];
			stepText(kSizeSteps, jump, t, sizeof(t));
			list(next(84.f, 12.f), std::string("Jump ") + t, [=](ui::Menu* g) { jumpMenu(g, d); }, true, "JUMP SIZE" + L);
			const struct { int p; const char* name; } cut[3] = {{D_KHIGH, "High"}, {D_KMID, "Mid"}, {D_KLOW, "Low"}};
			text(vg, x, y + (hh - 4.f) / 2.f, "cut", 11.f, hex(kDim), NVG_ALIGN_LEFT), x += 22.f;
			for (int n = 0; n < 3; n++) btn(next(40.f, n == 2 ? 12.f : 4.f), cut[n].name, on(d, cut[n].p), [=, p = deckParam(d, cut[n].p)] { flip(p); }, hex(kRed), true, 11.5f, std::string("CUT ") + cut[n].name + L);
			text(vg, x, y + (hh - 4.f) / 2.f, "only", 11.f, hex(kDim), NVG_ALIGN_LEFT), x += 27.f;
			for (int n = 0; n < kStemParts; n++) btn(next(50.f, n == kStemParts - 1 ? 12.f : 4.f), kPart[n], false, [=] { s->ask(A_STEM_ONLY, d, 1.0, n); }, kPartHue[n], k.apart, 11.f, std::string("ONLY ") + kPart[n] + L);
			const struct { int p; const char* name; } more_[3] = {{D_RESO, "Filter reso"}, {D_START, "Motor start"}, {D_BRAKE, "Motor stop"}};
			for (int n = 0; n < 3; n++) slide(next(72.f, n == 2 ? 12.f : 4.f), deckParam(d, more_[n].p), more_[n].name, kHue[d], more_[n].name + L);
			bool other = false;
			for (int o = 0; o < kDecks; o++) other = other || (o != d && v.deck[o].loaded);
			list(next(92.f), "Same piece as", [=](ui::Menu* g) {
				for (int o = 0; o < kDecks; o++) if (o != d && v.deck[o].loaded) g->addChild(createMenuItem(string::f("Deck %s, at the same place", kLetter[o]), "", [=] { twin(id, o, d); }));
			}, other && !k.playing, "SAME PIECE" + L);
			btn(next(66.f), "Take it off", false, [=] { bare(*s, id, d), s->ask(A_EJECT, d); }, kHue[d], k.loaded && !k.playing, 11.5f, "TAKE OFF" + L);
		}
	}
	void theMix(Rect r) {
		Rows a(r);
		label(a, 82.f, "Crossfader", hex(kDim));
		for (int c = 0; c < 3; c++) btn(a.next(118.f), kCurves[c], std::fabs(at(globalParam(G_CURVE)) - c * 0.5f) < 0.2f, [=] { set(globalParam(G_CURVE), c * 0.5f); });
		a.line();
		label(a, 82.f, "Tempo", hex(kDim));
		pickOf(a.next(146.f), "From: ", globalParam(G_LEAD), {"the session", "the deck"}, "MIX WHO LEADS");
		pickOf(a.next(130.f), "Start: ", globalParam(G_PLAYAT), {"at once", "on the beat", "on the bar"}, "MIX START AT");
		btn(a.next(86.f), "Auto gain", at(globalParam(G_AUTOGAIN)) > 0.5f, [=] { flip(globalParam(G_AUTOGAIN)); }, hex(kFaint), true, 12.f, "MIX AUTO GAIN");
		btn(a.next(140.f), "DJ controller…", false, [this] { controllerMenu(); }, hex(kAccent), true, 12.f, "MIX CONTROLLER");
		a.line();
		label(a, 82.f, "Headphones", hex(kDim));
		const struct { int p; const char* name; } to[3] = {{globalParam(G_CUEMIX), "Cue / mix"}, {globalParam(G_CUELEVEL), "Headphones"}, {globalParam(G_MASTER), "Level"}};
		for (const auto& k : to) slide(a.next(150.f), k.p, k.name, hex(kFaint), std::string("MIX ") + k.name);
		btn(a.next(170.f), "Decks left, mix right", at(globalParam(G_SPLIT)) > 0.5f, [=] { flip(globalParam(G_SPLIT)); }, hex(0x5AB8F0), true, 12.f, "MIX SPLIT");
	}
	void browser(Rect r) {
		thin = !big && r.size.y < 100.f;
		if (!thin) {
			tabsOf(Rect(r.pos, Vec(kTabW, r.size.y)));
			r.pos.x += kTabW + 4.f, r.size.x -= kTabW + 4.f;
		}
		kit::box(vg, r, hex(kPanel), 6.f);
		if (!thin && below) {
			const Rect in(r.pos.plus(Vec(10, 8)), r.size.minus(Vec(20, 14)));
			nvgSave(vg), nvgIntersectScissor(vg, r.pos.x, r.pos.y, r.size.x, r.size.y);
			clip = r;
			below == 1 ? thisFile(in) : below == 2 ? theLists(in) : below == 3 ? markers(in) : below == 4 ? theDecks(in) : theMix(in);
			nvgRestore(vg);
			clip = box.zeroPos();
			return;
		}
		const float sw = 168.f;
		words_->box = Rect(r.pos.plus(Vec(sw + 8.f, 5.f)), Vec(std::min(420.f, r.size.x - sw - 300.f), 24));
		const Progress p = lib().progress();
		{
			clip = r;
			const Vec to(words_->box.getRight() + 8.f, r.pos.y + 5.f);
			btn(Rect(to, Vec(66, 24)), big ? "Decks" : "Big list", big || (thin && !p.files), [=] { big = !big, byItself = false; }, hex(kAccent), true, 12.f, "BIG LIST");
			const std::string said = p.toAnalyse ? string::f(paused_ ? "%d to go, paused" : heavy_ ? "%d to go, waits" : "%d to go", p.toAnalyse) : p.scanning ? "looking…" : string::f("%d", int(rows.size()));
			text(vg, r.getRight() - 10.f, r.pos.y + 17.f, said, 12.f, hex(p.toAnalyse && !paused_ ? kAccent : kDim), NVG_ALIGN_RIGHT);
			if (p.toAnalyse) {  // a click: the files wait, or go on
				const Rect b(Vec(r.getRight() - 150.f, r.pos.y + 6.f), Vec(144, 22));
				words["TO GO"] = b, zone(b, [] { paused_ = !paused_; });
			}
			if (const int n = bench().waiting()) {  // the line of the stems
				const float x0 = to.x + 76.f, x1 = r.getRight() - (p.toAnalyse ? 156.f : 60.f);
				if (x1 - x0 > 60.f) text(vg, x1, r.pos.y + 17.f, string::f("at work: %d, %d %%", n, int(bench().done() * 100.f)), 12.f, hex(kAccent), NVG_ALIGN_RIGHT, false, x1 - x0);
			}
			if (thin) {  // the window is low: the line of the search alone
				text(vg, r.pos.x + 12.f, r.pos.y + 17.f, p.files ? "The files" : "No music yet", 12.5f, hex(kDim), NVG_ALIGN_LEFT);
				clip = box.zeroPos();
				return;
			}
		}
		// to the left: the folders and the lists
		clip = Rect(r.pos, Vec(sw, r.size.y));
		nvgSave(vg), nvgIntersectScissor(vg, r.pos.x, r.pos.y, sw, r.size.y);
		float y = r.pos.y + 5.f - side;
		auto item = [&](const std::string& t, bool lit, Fn f, Fn menu = nullptr, uint32_t c = kText) {
			const Rect b(Vec(r.pos.x + 5.f, y), Vec(sw - 10.f, 21));
			if (lit || over(b)) kit::box(vg, b, hex(lit ? kHover : kRaised), 3.f);
			text(vg, b.pos.x + 7.f, b.getCenter().y, t, 12.5f, hex(lit ? kText : c), NVG_ALIGN_LEFT, lit, b.size.x - 12.f);
			words[t] = b;
			zone(b, std::move(f)).menu = std::move(menu);
			y += 22.f;
		};
		const bool match = q.sort == Sort::MATCH;
		item("Everything", q.folder.empty() && !q.list && !match, [=] { look([](Search& a) { a = Search(), a.sorted = true; }); });
		item("What mixes now", match, [=] { look([](Search& a) { a = Search(), a.sorted = true, a.sort = Sort::MATCH, a.onlyMatch = true; }); }, nullptr, kGreen);
		item("Genres…", false, [this] { genreMenu(); });
		for (const std::string& p : lib().folders())
			item(system::getFilename(p), q.folder == p, [=] { look([=](Search& a) { a.folder = p, a.list = 0, a.onlyMatch = false; if (a.sort == Sort::MATCH) a.sort = Sort::ARTIST; }); }, [=] {
				ui::Menu* g = createMenu();
				g->addChild(createMenuLabel(p));
				g->addChild(createMenuItem("Look for new files", "", [] { lib().rescan(); }));
				g->addChild(createMenuItem("Leave this folder (nothing is deleted)", "", [=] { lib().removeFolder(p), again(); }));
			});
		item("+ Add a folder", false, [this] { addFolder(); }, nullptr, kAccent);
		y += 5.f;
		for (const Playlist& p : lib().playlists())
			item(p.name, q.list == p.id, [=, l = p.id] { look([=](Search& a) { a = Search(), a.list = l; }); }, [=, l = p.id, was = p.name] {
				ui::Menu* g = createMenu();
				Field* n = new Field;
				n->box.size = Vec(180, 26), n->text = was;
				n->enter = [=] { lib().renamePlaylist(l, n->text), again(), g->getAncestorOfType<ui::MenuOverlay>()->requestDelete(); };
				g->addChild(n);
				g->addChild(createMenuItem("Write it as M3U8", "", [=] { writeList(l, was); }));
				g->addChild(createMenuItem("Delete the list (the files stay)", "", [=] { lib().deletePlaylist(l); if (q.list == l) q.list = 0; again(); }));
			}, kDim);
		item("+ A new list", false, [=] { newList(); }, nullptr, kAccent);
		if (const std::string t = string::trim(words_->getText()); !t.empty() && !match) item("+ Keep this search", false, [=] {
			Search a = q;
			a.words = t;
			const uint64_t l = lib().newSmart(t, a);  // a list that fills itself
			words_->setText(""), look([=](Search& b) { b = Search(), b.list = l; });
		}, nullptr, kAccent);
		item("+ From Traktor, rekordbox, M3U", false, [=] { importList(); }, nullptr, kAccent);
		nvgRestore(vg);
		side = math::clamp(side, 0.f, std::max(0.f, y + side - r.pos.y - r.size.y));
		{  // the wheel goes to the list under the buttons
			Zone z;
			z.r = clip, z.wheel = [=](float d) { side -= d; };
			zones.insert(zones.begin(), z);
			for (Zone& a : zones) if (!a.wheel && clip.contains(a.r.getCenter())) a.wheel = z.wheel;
		}
		// the list
		const Rect l(Vec(r.pos.x + sw, r.pos.y), Vec(r.size.x - sw, r.size.y));
		clip = l;
		struct Col { const char* name; Sort sort; float w; int align; };
		const float rest = l.size.x - 12.f - 52.f - 40.f - 44.f - 40.f - 54.f;
		const Col cols[] = {{"BPM", Sort::BPM, 52, 2}, {"Key", Sort::KEY, 40, 1}, {"Title", Sort::TITLE, rest * 0.4f, 0}, {"Artist", Sort::ARTIST, rest * 0.34f, 0}, {"Genre", Sort::GENRE, rest * 0.26f, 0}, {"Time", Sort::SECONDS, 44, 2}, {"Hard", Sort::ENERGY, 40, 1}, {"Stars", Sort::RATING, 54, 1}};
		const float hy = r.pos.y + 34.f;
		float x = l.pos.x + 6.f;
		for (const Col& c : cols) {
			const Rect b(Vec(x, hy), Vec(c.w, 18));
			const bool me = q.sorted && q.sort == c.sort;
			text(vg, c.align == 2 ? b.getRight() - 6.f : c.align ? b.getCenter().x : b.pos.x + 4.f, b.getCenter().y, c.name + std::string(me ? q.down ? " –" : " +" : ""), 11.f, hex(me ? kText : kFaint), c.align == 2 ? NVG_ALIGN_RIGHT : c.align ? NVG_ALIGN_CENTER : NVG_ALIGN_LEFT);
			words[c.name] = b;
			zone(b, [=, sort = c.sort] { look([=](Search& a) { a.down = a.sorted && a.sort == sort && !a.down, a.sorted = true, a.sort = sort, a.onlyMatch = false; }); });
			x += c.w;
		}
		const Rect body(Vec(l.pos.x, hy + 19.f), Vec(l.size.x, r.getBottom() - hy - 22.f));
		clip = body;
		nvgSave(vg), nvgIntersectScissor(vg, body.pos.x, body.pos.y, body.size.x, body.size.y);
		if (rows.empty()) {
			const bool none = !p.files;
			text(vg, body.getCenter().x, body.pos.y + 26.f, none ? "Add the folder where your music is, or drop files on a deck" : "Nothing answers to that", 14.f, hex(kDim), NVG_ALIGN_CENTER);
			if (none && body.size.y > 70.f) btn(Rect(Vec(body.getCenter().x - 70.f, body.pos.y + 42.f), Vec(140, 26)), "Add a folder", true, [this] { addFolder(); });
		}
		tall = body.size.y;
		scroll = math::clamp(scroll, 0.f, std::max(0.f, rows.size() * kRow - body.size.y));
		zone(body).wheel = [=](float d) { scroll -= d; };
		for (size_t n = size_t(scroll / kRow); n < rows.size() && n * kRow - scroll < body.size.y; n++) {
			const Facts* f = lib().get(rows[n]);
			if (!f) continue;
			const uint64_t t = rows[n];
			const Rect b(Vec(body.pos.x + 3.f, body.pos.y + n * kRow - scroll), Vec(body.size.x - 6.f, kRow - 1.f));
			int where = -1;
			for (int d = 0; d < kDecks; d++) if (s->piece[d].id == t) where = d;
			if (t == chosen_ || over(b)) kit::box(vg, b, hex(t == chosen_ ? kHover : kRaised), 3.f);
			if (where >= 0) kit::box(vg, Rect(b.pos, Vec(3, b.size.y)), kHue[where], 0.f);
			const uint32_t c = f->missing || !f->bad.empty() ? kFaint : kText;
			const std::string cell[] = {f->grid.ok() ? string::f("%.2f", f->grid.bpm) : f->bad.empty() ? "…" : "–", wheelName(f->key), f->title.empty() ? system::getStem(f->path) : f->title, f->bad.empty() ? f->artist : f->bad, f->genre, clock(f->seconds), f->energy > 0.f ? string::f("%d", int(f->energy + 0.5f)) : "", std::string(size_t(math::clamp(f->rating, 0, 5)), '*')};
			x = l.pos.x + 6.f;
			for (int k = 0; k < 8; k++) {
				const int a = cols[k].align;
				text(vg, a == 2 ? x + cols[k].w - 6.f : a ? x + cols[k].w / 2 : x + 4.f, b.getCenter().y, cell[k], 12.5f, k == 1 && f->key >= 0 ? hex(kGreen) : hex(k == 2 || k == 0 ? c : kDim), a == 2 ? NVG_ALIGN_RIGHT : a ? NVG_ALIGN_CENTER : NVG_ALIGN_LEFT, k == 2 && t == chosen_, cols[k].w - 8.f);
				x += cols[k].w;
			}
			if (bench().has(t))  // four bars at the end of its title: its parts are there
				for (int q = 0; q < kStemParts; q++) kit::box(vg, Rect(Vec(l.pos.x + 6.f + cols[0].w + cols[1].w + cols[2].w - 20.f + q * 4.f, b.getCenter().y - 4.f), Vec(3, 8)), kPartHue[q], 1.f);
			if (n < 40) words[string::f("ROW %d", int(n) + 1)] = b;
			Zone& z = zone(b, [=] { chosen_ = t; });
			z.menu = [=] { chosen_ = t, rowMenu(t); };
			z.twice = [=] { chosen_ = t, loadChosen(-1); };
			z.wheel = [=](float d) { scroll -= d; };
			z.drag = [=](Vec, Vec all) { if (all.norm() > 6.f) carried = t; };
			z.end = [=] { drop(); };
		}
		nvgRestore(vg);
		clip = box.zeroPos();
	}
	int deckAt(Vec p) const {
		for (auto& a : places) if (a.first.contains(p)) return a.second;
		return -1;
	}
	void drop() {
		const uint64_t t = carried;
		carried = 0;
		if (const int d = deckAt(mouse); t && d >= 0) put(id, d, t), taken();
	}
	void onPathDrop(const PathDropEvent& e) override {
		if (!s || e.paths.empty()) return;
		e.consume(this);
		const int d = deckAt(e.pos);
		uint64_t first = 0;
		int files = 0;
		for (const std::string& p : e.paths) {
			if (system::isDirectory(p)) { lib().addFolder(p); continue; }
			if (!canRead(p)) continue;
			const uint64_t t = lib().addFile(p);
			if (!first) first = t;
			files++;
			if (q.list && d < 0) lib().putIn(q.list, t);
		}
		if (first) chosen_ = first;
		if (first && d >= 0) put(id, d, first);
		else if (!files && !system::isDirectory(e.paths[0])) say("CONFLUENCE reads WAV, AIFF, MP3, FLAC, OGG and M4A", true);
		again();
	}

	// --- all of it --------------------------------------------------------------------------------------
	void draw(const DrawArgs& a) override {
		begin(a.vg);
		kit::box(vg, clip, hex(kGround), 0.f);
		if (!s) return;
		places.clear();
		const float W = box.size.x, Ht = box.size.y;
		top(Rect(Vec(0, 0), Vec(W, 32)));
		float y = 34.f;
		const bool four = decks == 4;
		const float dh = four ? 148.f : 233.f;
		float wave = math::clamp((Ht - 34.f) * (four ? 0.075f : 0.105f), 40.f, 110.f);
		if (!four && !big) wave = std::min(wave, std::max(12.f, (Ht - dh - 86.f) / 2.f));  // a low window: the line of the search stays in it
		for (int n = 0; n < decks; n++) {
			static const int up[4] = {2, 0, 1, 3};
			running(Rect(Vec(4, y), Vec(W - 8.f, wave)), four ? up[n] : n);
			y += wave + 2.f;
		}
		y += 4.f;
		if (!big) {
			const float mw = math::clamp(W * (four ? 0.32f : 0.2f), four ? 330.f : 210.f, four ? 440.f : 270.f), dw = (W - mw - 16.f) / 2.f;
			const float hall = four ? 2.f * dh + 4.f : dh;
			deck(Rect(Vec(4, y), Vec(dw, dh)), 0, !four), deck(Rect(Vec(12.f + dw + mw, y), Vec(dw, dh)), 1, !four);
			if (four) deck(Rect(Vec(4, y + dh + 4.f), Vec(dw, dh)), 2, false), deck(Rect(Vec(12.f + dw + mw, y + dh + 4.f), Vec(dw, dh)), 3, false);
			mixer(Rect(Vec(8.f + dw, y), Vec(mw, hall)));
			y += hall + 6.f;
		}
		browser(Rect(Vec(4, y), Vec(W - 8.f, std::max(34.f, Ht - y - 4.f))));
		OpaqueWidget::draw(a);
		if (carried) {
			if (const int d = deckAt(mouse); d >= 0)
				for (auto& p : places) if (p.second == d) frame(vg, p.first, v.deck[d].playing ? hex(kRed) : kHue[d], 6.f, 2.f);
			if (const Facts* f = lib().get(carried)) {
				const float w = std::min(300.f, textW(vg, f->shown(), 13.f) + 20.f);
				kit::box(vg, Rect(mouse.plus(Vec(10, 6)), Vec(w, 24)), hex(kHover), 5.f);
				text(vg, mouse.x + 20.f, mouse.y + 18.f, f->shown(), 13.f, hex(kText), NVG_ALIGN_LEFT, false, w - 16.f);
			}
		}
	}
};

static void listTaken() { if (page_) page_->taken(); }
static void walk(int lines) {
	if (!page_ || page_->rows.empty()) return;
	auto& r = page_->rows;
	const auto it = std::find(r.begin(), r.end(), chosen_);
	const int n = it == r.end() ? 0 : math::clamp(int(it - r.begin()) + lines, 0, int(r.size()) - 1);
	chosen_ = r[size_t(n)], page_->sought(), page_->show(n);
}
widget::Widget* createDecks() { return new Page; }
static int64_t firstTable() {
	for (Item& i : H().items) if (dynamic_cast<Seat*>(i.m)) return i.id;
	return -1;
}
std::string decksSay() {
	Seat* s = seatOf(firstTable());
	if (!s) return "no table\n";
	const View v = s->table.look();
	std::string t = string::f("clock %.2f, %s, %d files\n", v.bpm, v.session ? "session" : v.leader >= 0 ? kLetter[v.leader] : "nobody", int(lib().search(Search()).size()));
	for (int d = 0; d < kDecks; d++) {
		const DeckView& k = v.deck[d];
		if (!k.loaded) { t += string::f("%s empty%s\n", kLetter[d], s->piece[d].wait ? ", waits" : ""); continue; }
		t += string::f("%s %s %.2f of %.2f at %.2f%s%s \"%s\" cues", kLetter[d], k.playing ? "plays" : "stopped", k.bpm, k.grid.bpm, k.pos, k.loop ? " loop" : "", k.touched ? " touched" : "", s->title(d));
		for (int n = 0; n < kCues; n++) t += k.cueOn[n] ? '1' : '0';
		t += string::f(" vol %.2f low %.2f", s->table.v[deckParam(d, D_FADER)], s->table.v[deckParam(d, D_LOW)]);
		if (k.apart) {
			t += " parts ";
			for (int q = 0; q < kStemParts; q++) t += s->table.cut(d, q) ? '0' : '1';
			t += string::f(" voice %.2f", s->table.v[stemParam(d, T_VOICE)]);
		}
		if (bench_)
			for (const bool also : {false, true})
				if (const int place = also ? bench_->alsoPlace(k.id) : bench_->place(k.id); place >= 0) t += string::f(" %s %s", also ? "notes" : "apart", place ? "waits" : "now");
		t += "\n";
	}
	return t;
}
void decksPut(const std::string& file, int deck) {
	if (const uint64_t id = lib().addFile(file)) chosen_ = id, put(firstTable(), deck, id);
}
int decksFree() {
	if (Seat* s = seatOf(firstTable())) {
		const View v = s->table.look();
		for (int d = 0; d < kDecks; d++) if (!v.deck[d].loaded && !s->piece[d].wait) return d;
	}
	return -1;
}
bool decksWait() {
	Seat* s = seatOf(firstTable());
	for (int d = 0; s && d < kDecks; d++) if (s->piece[d].wait) return true;
	return !loading_.empty() || !parting_.empty() || !after_.empty() || !late_.empty() || (bench_ && (bench_->waiting() || bench_->model() == StemsBench::MAKING));
}
void decksModel(const std::string& file) { bench().useModel(file); }
void decksNotes(const std::string& file, int deck, const std::string& what, bool sixteenths) {
	Seat* s = seatOf(firstTable());
	if (s && deck >= 0 && deck < kDecks) notesToFile(s->table.look().deck[deck].id, what == "melody" ? notes::MELODY : what == "bass" ? notes::BASSLINE : what == "drums" ? notes::BEAT : notes::PARTS, sixteenths, file);
}
void decksPour(int deck, int bars, const std::string& part, int64_t machine) {
	int q = -1;
	for (int k = 0; k < kStemParts; k++) if (string::uppercase(part) == kPart[k]) q = k;
	if (deck >= 0 && deck < kDecks) notesToMachine(firstTable(), deck, bars, q, part == "whole-bass" ? notes::BASSLINE : part == "whole-drums" ? notes::BEAT : notes::MELODY, machine);
}
void decksApart(int deck) { if (Seat* s = seatOf(firstTable()); s && deck >= 0 && deck < kDecks) takeApart(s->table.look().deck[deck].id, true); }
void decksDrop(int deck, bool notes) {
	Seat* s = seatOf(firstTable());
	if (!s || deck < 0 || deck >= kDecks) return;
	const uint64_t id = s->table.look().deck[deck].id;
	notes ? stopNotes(id) : bench().giveUp(id, StemsBench::STEMS);
}
bool decksHere() { return seatOf(current()) != nullptr; }
/// What changed is written, then the threads are waited for: all of them stop where they are.
void decksClose() {
	for (Parting& p : parting_) *p.stop = true;
	if (bench_) bench_->leave();
	lib_.reset();
	loading_.clear(), parting_.clear(), after_.clear(), late_.clear(), bench_.reset();
}
}  // namespace shell
