// The page of a machine, in place of its panel: res/pages/<machine>.js draws it, read as a tree by Js.cpp (dom.js, pont.js: what stands around
// it), Toile.cpp lays it down, and every setting, word and menu is the panel's own (core/AppSheet.hpp), which goes on
// behind. A machine has its page when res/pages has it; the panel stays one click away (the menu of the machine).
#include "Shell.hpp"
#include "Kit.hpp"
#include "Js.hpp"
#include "Toile.hpp"
#include "../host/Host.hpp"
#include "../host/Keys.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/AppImage.hpp"
#include "../../src/core/AppMore.hpp"
#include "../../src/core/AppSheet.hpp"
#include "../../src/core/AppSmall.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Editor.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/PatternMenu.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/facades/NoteWays.hpp"
#include "../../src/theory/Theory.hpp"
#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

using namespace rack;
using host::Item;

namespace shell {
static host::Host& H() { return host::get(); }
/// SÈVE is no machine of the list (Host.hpp): its page comes while it is open, over the machine chosen.
static Item* itemOf(int64_t id) {
	Item* i = H().find(id);
	return i || !H().seve.m || H().seve.id != id ? i : &H().seve;
}
static Item* asked() { return !seveOpen() ? H().find(current()) : H().seve.m ? &H().seve : nullptr; }
static constexpr float kWide = kPageWide;  // the pages are drawn that wide, in their own units
static constexpr float kLow = kPageLow, kHigh = 1250.f;

static std::string lower(std::string s) {
	for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c + 32);
	return s;
}
static bool readFile(const std::string& path, std::string& out) {
	std::ifstream f(path, std::ios::binary);
	if (!f) return false;
	std::ostringstream o;
	o << f.rdbuf();
	return out = o.str(), true;
}
static std::string fileOf(const std::string& name) { return asset::system("machines/res/pages/" + name + ".arb"); }
static std::string quoted(const char* s) {
	std::string o = "\"";
	for (; *s; s++) {
		const unsigned char c = static_cast<unsigned char>(*s);
		if (c == '"' || c == '\\') o += '\\', o += char(c);
		else if (c < 32) o += ' ';
		else o += char(c);
	}
	return o + "\"";
}
template <class T> static T* within(widget::Widget* w) {
	if (!w) return nullptr;
	if (T* t = dynamic_cast<T*>(w)) return t;
	for (widget::Widget* c : w->children)
		if (T* t = within<T>(c)) return t;
	return nullptr;
}
// Use the panel's track and edit gesture, including Undo. A file still goes
// through Instrument::takeSound in Finder.cpp.
bool finderPutVoice(int64_t id, int voice) {
	Item* item = H().find(id);
	if (!item || !item->m || !item->m->model || item->m->model->slug != "Foret") return false;
	auto* sheet = within<appcore::Sheet>(item->mw);
	if (!sheet) return false;
	uint32_t key = 0;
	const int count = sheet->sheetCount(key);
	auto* drums = within<appcore::Drums>(item->mw);
	const int track = drums ? drums->drumTrack() : sheet->sheetElementNow();
	const std::string target = std::to_string(track + 1) + "_voice";
	for (int n = 0; n < count; ++n) {
		appcore::SheetCell c;
		sheet->sheetCell(n, c);
		if (target != c.key || c.element != track) continue;
		sheet->sheetSet(n, float(voice), true);
		sheet->sheetEnd();
		return true;
	}
	return false;
}

/// The menu one of the things of the machine opens: "section" 3 of SENTIER...
static bool menuOf(widget::Widget* w, const char* what, int n) {
	if (appcore::Menus* m = dynamic_cast<appcore::Menus*>(w); m && m->menuOf(what, n)) return true;
	for (widget::Widget* c : w->children)
		if (menuOf(c, what, n)) return true;
	return false;
}

/// A whole menu, that of a right click on the machine or another, read out of sight: the page shows its lines as buttons and
/// lists of its own. A line is found by its way, "Sound > Keep this one": each part the beginning of a text, capitals or not.
struct Book {
	widget::Widget* over = nullptr;
	ui::Menu* top = nullptr;
	std::vector<ui::Menu*> made;  // the menus inside, opened to be read
	explicit Book(const std::function<void()>& open) {
		const size_t was = APP->scene->children.size();
		open();
		if (APP->scene->children.size() <= was) return;
		over = APP->scene->children.back();
		APP->scene->removeChild(over);
		for (widget::Widget* c : over->children) if (ui::Menu* m = dynamic_cast<ui::Menu*>(c)) top = m;
	}
	~Book() {
		for (ui::Menu* m : made) delete m;
		delete over;
	}
	Book(const Book&) = delete;
	Book& operator=(const Book&) = delete;
	static bool begins(const std::string& text, const std::string& word) {
		return text.size() >= word.size() && !strncasecmp(text.c_str(), word.c_str(), word.size());
	}
	static std::string text(widget::Widget* w) {
		if (ui::MenuItem* i = dynamic_cast<ui::MenuItem*>(w)) return i->text;
		if (ui::MenuLabel* l = dynamic_cast<ui::MenuLabel*>(w)) return l->text;
		if (ui::Slider* s = dynamic_cast<ui::Slider*>(w)) return s->quantity ? s->quantity->getLabel() : std::string();
		return "";
	}
	ui::Menu* inside(widget::Widget* w) {
		ui::MenuItem* i = dynamic_cast<ui::MenuItem*>(w);
		ui::Menu* m = i ? i->createChildMenu() : nullptr;
		if (m) made.push_back(m);
		return m;
	}
	/// The menu under `way`, "": the first one. nullptr: no such lines.
	ui::Menu* under(const std::string& way) {
		ui::Menu* in = top;
		for (size_t at = 0; in && at < way.size();) {
			const size_t end = std::min(way.find(" > ", at), way.size());
			const std::string word = way.substr(at, end - at);
			ui::Menu* next = nullptr;
			for (widget::Widget* c : in->children)  // two lines may begin so, one of them with nothing inside
				if (!next && begins(text(c), word)) next = inside(c);
			in = next, at = end + 3;
		}
		return in;
	}
	/// The line at the end of `way`.
	widget::Widget* find(const std::string& way) {
		const size_t cut = way.rfind(" > ");
		ui::Menu* in = under(cut == std::string::npos ? std::string() : way.substr(0, cut));
		const std::string word = cut == std::string::npos ? way : way.substr(cut + 3);
		if (in && !word.empty())
			for (widget::Widget* c : in->children)
				if (!dynamic_cast<ui::MenuLabel*>(c) && begins(text(c), word)) return c;
		return nullptr;
	}
	/// The lines under `way`: [text, what is at its right, kind, off, value, least, most] each; kind 0 a title, 1 a line,
	/// 2 more lines inside, 3 a knob.
	std::string lines(const std::string& way) {
		ui::Menu* in = under(way);
		std::string o = "[";
		if (in) for (widget::Widget* c : in->children) {
			const std::string t = text(c);
			ui::MenuItem* i = dynamic_cast<ui::MenuItem*>(c);
			ui::Slider* s = dynamic_cast<ui::Slider*>(c);
			if (t.empty() || !c->visible) continue;
			if (i) i->step();  // its check, what is at its right
			const bool more = i && i->rightText.find(RIGHT_ARROW) != std::string::npos;
			o += string::f("%s[%s,%s,%d,%d,%.6g,%.6g,%.6g]", o.size() > 1 ? "," : "", quoted(t.c_str()).c_str(), quoted(i ? i->rightText.c_str() : "").c_str(), s ? 3 : more ? 2 : i ? 1 : 0, i && i->disabled ? 1 : 0,
			               s && s->quantity ? s->quantity->getValue() : 0.f, s && s->quantity ? s->quantity->getMinValue() : 0.f, s && s->quantity ? s->quantity->getMaxValue() : 0.f);
		}
		return o + "]";
	}
	/// As a click on that line; a knob takes `v`. `dry`: only whether it can be.
	bool act(const std::string& way, float v, bool dry = false) {
		widget::Widget* w = find(way);
		if (ui::Slider* s = dynamic_cast<ui::Slider*>(w)) return s->quantity ? (dry ? void() : s->quantity->setValue(v)), true : false;
		ui::MenuItem* i = dynamic_cast<ui::MenuItem*>(w);
		if (!i || i->disabled) return false;
		if (!dry) i->doAction(true);
		return true;
	}
};

/// Where a phrase copied from another machine goes, by machine: its line ("T": the track it shows); `cond`: its steps have the
/// conditions of RACINE, by the same numbers.
struct Tuned { const char *slug, *line; bool cond; };
static const Tuned kTuned[] = {{"racine", "A", true}, {"spore", "A", true}, {"canopee", "M", true}, {"pollen", "M", true}, {"source", "M", true}, {"atelier", "A", false}, {"lisiere", "T", false}};
/// The phrase of line `line` of a machine written over the one of another, as far from the root of the key: the notes, their
/// length, velocity, chance, repeats, slides. One Undo there. A machine of chords gets every note, the others the highest.
inline void copyPhrase(appcore::Steps* from, const std::string& line, appcore::Steps* to, const std::string& over, bool cond) {
	std::vector<std::string> steps;
	int length = 0;
	from->stepsRead(line.c_str(), steps, length);
	length = std::min(length, int(steps.size()));
	if (length < 1) return;
	const bool chords = over[0] != 'M' && !cond;
	to->stepsWrite(over.c_str(), length - 1, "{\"end\":1}", true);
	for (int i = 0, held = 0; i < length; i++) {
		json_error_t bad;
		json_t* o = json_loads(steps[size_t(i)].c_str(), 0, &bad);
		const auto of = [o](const char* k, double none) { json_t* v = o ? json_object_get(o, k) : nullptr; return json_is_number(v) ? json_number_value(v) : json_is_true(v) ? 1.0 : none; };
		std::string t = "{\"x\":1";
		if (of("on", 0.0) != 0.0) {
			std::vector<int> n;
			if (json_t* l = json_object_get(o, "n"); json_is_array(l))
				for (size_t k = 0; k < json_array_size(l); k++) n.push_back(int(std::lround(json_number_value(json_array_get(l, k)))));
			if (n.empty()) n.push_back(int(std::lround(of("s", 0.0))));
			t += ",\"on\":1";
			if (chords) {
				t += ",\"n\":[";
				for (size_t k = 0; k < n.size() && k < 4; k++) t += string::f(k ? ",%d" : "%d", n[k]);
				t += "]";
			}
			else t += string::f(",\"s\":%d", *std::max_element(n.begin(), n.end()));
			for (const char* w : {"v", "p", "r", "a", "sl", "mi", "c"})
				if (const double v = of(w, -1e9); v > -1e8 && (cond || *w != 'c')) t += string::f(",\"%s\":%g", w, v);
			held = int(of("l", 1.0)) - 1;
		}
		else if (of("t", 0.0) != 0.0 || held-- > 0) t += ",\"t\":1";
		if (o) json_decref(o);
		to->stepsWrite(over.c_str(), i, t + "}", false);
	}
}

/// The settings every machine has beside its own: the four effects of Push Core, DIRECTION, HUMAN, FREEDOM.
static void commons(Instrument* inst, std::vector<appcore::More>& out) {
	appcore::MoreList l{out};
	static const char* const effect[4] = {"BUS_A", "BUS_B", "BUS_C", "BUS_D"};
	static const char* const level[4] = {"BUS_A_LEVEL", "BUS_B_LEVEL", "BUS_C_LEVEL", "BUS_D_LEVEL"};
	const std::vector<appcore::BusType> types = appcore::busTypes();
	for (int b = 0; b < 4 && H().core; b++) {
		l.add(effect[b], "", 0.f, float(types.size()) - 1.f, 0.f, true, [=] {
			const int t = core::busesLink().type(b);
			for (size_t n = 0; n < types.size(); n++) if (types[n].type == t) return float(n);
			return 0.f;
		}, [=](float v) { busTurn(b, 0, float(types[size_t(math::clamp(int(std::lround(v)), 0, int(types.size()) - 1))].type)); })
			.words = [=](float v) { return types[size_t(math::clamp(int(std::lround(v)), 0, int(types.size()) - 1))].name; };
		const int p = appcore::returnParam(b);
		l.add(level[b], "", 0.f, 1.f, 0.f, false, [=] {
			engine::ParamQuantity* q = H().core ? H().core->m->getParamQuantity(p) : nullptr;
			return q ? q->getScaledValue() : 0.f;
		}, [=](float v) { if (H().core) appcore::turnMix(H().core->m, p, v, appcore::pageMixGesture); })
			.words = [=](float v) {
				engine::ParamQuantity* q = H().core ? H().core->m->getParamQuantity(p) : nullptr;
				return q && std::fabs(q->getScaledValue() - v) < 1e-4f ? q->getDisplayValueString() + q->getUnit() : string::f("%.0f %%", v * 100.f);
			};
	}
	if (!inst) return;
	if (inst->playDirHas())
		l.add("DIRECTION", "Direction", 0.f, float(core::kPlayDirs - 1), 0.f, true, [=] { return float(inst->playDir()); }, [=](float v) { inst->dirAsk.store(int(std::lround(v))); })
			.words = [](float v) { return std::string(core::kPlayDirNames[core::clampPlayDir(int(std::lround(v)))]); };
	l.add("RACK_FILL", "Fill", 0.f, 1.f, 0.f, true, [=] { return inst->rackFillNow() ? 1.f : 0.f; }, [=](float v) { inst->fillAsk.store(v > 0.5f); });
	if (inst->libertyHas()) l.add("FREEDOM", "Freedom", 0.f, 1.f, 0.f, false, [=] { return inst->liberty(); }, [=](float v) { inst->askLiberty(v); });
	static constexpr int kHuman[7] = {0, 10, 20, 35, 50, 75, 100};  // facades: "Human (humanize)" of the right click
	l.add("HUMAN", "Like A Player", 0.f, 7.f, 0.f, true, [=] {
		const int p = inst->feelSet.ownPercent();
		int n = 0;
		for (int k = 1; k < 7; k++) if (std::abs(kHuman[k] - p) < std::abs(kHuman[n] - p)) n = k;
		return p < 0 ? 0.f : float(n + 1);
	}, [=](float v) {
		const int n = math::clamp(int(std::lround(v)), 0, 7);
		inst->feelSet.own.store(n ? float(kHuman[n - 1]) / 100.f : core::feel::Setting::kRack);
	}).words = [](float v) { const int n = math::clamp(int(std::lround(v)), 0, 7); return n ? string::f("%d %%", kHuman[n - 1]) : std::string("AS PUSH CORE"); };
	l.hold("HUMAN_NEW", "Another Player", [=](bool on) { if (on) inst->feelSet.gen(random::u32()); });
}

/// The settings of the panel, then those it has no knob for (core/AppMore.hpp): the page knows no difference.
struct Wide : appcore::Sheet {
	appcore::Sheet* in = nullptr;
	std::vector<appcore::More> more;
	int base = 0;
	const appcore::More* at(int n) const { return n >= base && size_t(n - base) < more.size() ? &more[size_t(n - base)] : nullptr; }
	std::function<void()> fill;  // makes `more`; again when the table of the machine is made again (another engine, another family)
	std::function<uint32_t()> of;  // which list it is
	uint32_t was = 0;
	bool made = false;
	int sheetCount(uint32_t& key) override {
		base = in ? in->sheetCount(key) : 0;
		if (of) key = key * 31u + of();
		if (!made || key != was) made = true, was = key, more.clear(), fill();
		return base + int(more.size());
	}
	void sheetCell(int n, appcore::SheetCell& out) override {
		const appcore::More* m = at(n);
		if (!m) { if (in) in->sheetCell(n, out); return; }
		out.key = m->key, out.name = m->name, out.element = m->element, out.min = m->min, out.max = m->max, out.def = m->def, out.stepped = m->stepped;
		std::snprintf(out.page, sizeof(out.page), "%s", m->page);
	}
	int sheetValue(int n, float& v, float& played) override {
		const appcore::More* m = at(n);
		if (!m) return in ? in->sheetValue(n, v, played) : 0;
		return v = played = m->get(), 0;
	}
	void sheetSet(int n, float v, bool first) override {
		if (const appcore::More* m = at(n)) m->set(m->stepped ? std::round(v) : v);
		else if (in) in->sheetSet(n, v, first);
	}
	void sheetEnd() override { if (in) in->sheetEnd(); }
	int sheetMod(int n) override {
		if (const appcore::More* m = at(n)) return m->mod;
		return in ? in->sheetMod(n) : -1;
	}
	void sheetWords(int n, float v, char* out, size_t size) override {
		const appcore::More* m = at(n);
		if (!m) { if (in) in->sheetWords(n, v, out, size); return; }
		const std::string t = m->words ? m->words(v) : m->stepped ? (m->max > 1.f ? string::f("%d", int(std::lround(v))) : std::string(v > 0.5f ? "on" : "off")) : string::f("%.0f %%", (v - m->min) / (m->max - m->min) * 100.f);
		std::snprintf(out, size, "%s", t.c_str());
	}
	void sheetUnlock(int n) override { if (in && !at(n)) in->sheetUnlock(n); }
	void sheetMenu(int n, bool list) override {
		const appcore::More* m = at(n);
		if (!m) { if (in) in->sheetMenu(n, list); return; }
		ui::Menu* menu = createMenu();
		const appcore::More c = *m;
		menu->addChild(createMenuLabel(c.name));
		if (list || (c.stepped && c.max > 1.f)) {
			for (int k = int(c.min); k <= int(c.max); k++) menu->addChild(createMenuItem(c.words ? c.words(float(k)) : string::f("%d", k), CHECKMARK(int(std::lround(c.get())) == k), [=] { c.set(float(k)); }));
			return;
		}
		menu->addChild(createMenuItem("Initialize (" + (c.words ? c.words(c.def) : string::f("%.3g", double(c.def))) + ")", "", [=] { c.set(c.def); }, std::fabs(c.get() - c.def) < 1e-6f));
	}
	void sheetElement(int e) override { if (in) in->sheetElement(e); }
	int sheetElementNow() const override { return in ? in->sheetElementNow() : 0; }
	const char* sheetButton(int n, int& state) override { return in ? in->sheetButton(n, state) : nullptr; }
	bool sheetPress(const char* name) override { return in && in->sheetPress(name); }
	core::EditorLink* sheetLink() override { return in ? in->sheetLink() : nullptr; }
	void bind(app::ModuleWidget* mw, Instrument* inst) {
		in = within<appcore::Sheet>(mw);
		made = false;
		auto* m = within<appcore::Mores>(mw);
		fill = [this, inst, m] {
			commons(inst, more);
			if (m) m->appMore(more);
		};
		of = [m] { return m ? m->appMoreKey() : 0u; };
	}
};

// The sound host edits the same cells as a page, including its extra settings.
std::unique_ptr<appcore::Sheet> machineSheet(app::ModuleWidget* mw) {
	auto sheet = std::make_unique<Wide>();
	sheet->bind(mw, dynamic_cast<Instrument*>(mw->module));
	return sheet;
}

// Change only the notes. Unseating a guest would also disconnect its MOD outputs.
struct GuestTurn : history::ModuleAction {
	int side, before, after;
	GuestTurn(int64_t guest, int s, int mode) : side(s), before(mode), after(mode == 2 ? 0 : 2) { moduleId = guest; }
	static void apply(const std::vector<GuestTurn>& changes) {
		if (changes.empty()) return;
		auto* a = new history::ComplexAction;
		a->name = "switch guest notes";
		for (const auto& change : changes) a->push(new GuestTurn(change.moduleId, change.side, change.before));
		a->redo();
		APP->history->push(a);
	}
	void put(int mode) {
		if (auto* g = dynamic_cast<appcore::Small*>(APP->engine->getModule(moduleId)))
			g->guestMode(side, mode);
	}
	void undo() override { put(before); }
	void redo() override { put(after); }
};

/// One machine's page: its engine, what it drew last.
struct One {
	uint64_t mixGesture = 0;  // SESSION and CORE send the last change while drawing after release
	LinkPanel panel;
	int64_t id = -1;
	std::string name, text, broken;  // `broken`: why it stopped; the panel comes back
	js::Engine js;
	toile::Drawing drawing;
	bool fresh = false, dirty = true;  // another text to read; to paint again
	Wide wide;
	appcore::Sheet* sheet = nullptr;  // `wide`
	appcore::Steps* steps = nullptr;
	uint32_t key = 0;
	int cells = 0;
	std::vector<float> value, played;
	std::vector<int> mods;  // appcore::Sheet::sheetMod
	std::vector<uint8_t> marks;  // appcore::Sheet::sheetValue: 1 the step's own, 2 moved, 4 it does nothing now
	struct Line { uint32_t key = 0; std::vector<std::string> steps; };
	std::map<std::string, Line> lines;  // the lines of steps, as they were read
	std::string places;  // where each of them plays
	uint64_t pen = 0;
	double seen = 0.0;
	std::string hint;
	app::ModuleWidget* mw = nullptr;
	// A reloaded session can reuse both the id and the panel address. The
	// sheet, its editor callbacks and pending clicks belong to this panel only.
	WeakPtr<app::ModuleWidget> owner;
	bool belongsTo(const Item* i) {
		return i && i->mw && owner.get() == i->mw;
	}
	Instrument* inst = nullptr;
	int root = -1, mood = -1, now = -2, next = -2;  // the key and the scenes, as the page was told
	uint32_t used = 0;
	int chain[32] = {};
	std::vector<int> struck;  // the notes the page plays, until the hand lets go
	double letAt = 0.0;
	int faults = 0;  // pictures in a row it could not make
	std::vector<std::pair<std::string, float>> later;  // the lines clicked in the menu of its name: the machine may go
	std::map<std::string, std::string> spots;  // what the page said of a word, until it draws again
	core::EditorLink* link() { return sheet ? sheet->sheetLink() : nullptr; }
	// the pictures a page takes from its machine (LUCIOLE, core/AppImage.hpp): the one that plays goes under the page, painted
	// again at each frame; the small ones are in it
	appcore::Image* image = nullptr;
	struct Picture { int img = 0; unsigned tex = 0; int w = 0, h = 0; NVGcontext* vg = nullptr; };  // `img`: the texture `tex`, as the NanoVG `vg` has it
	std::map<std::string, Picture> pictures;
	bool open_ = false;       // the page is open where the image that plays is
	uint32_t smalls = 0;      // appcore::Image::imageSerial, as the page was painted
	double smallsAt = 0.0;
	One() = default;
	One(const One&) = delete;
	One& operator=(const One&) = delete;
	~One() { let(), dropPictures(); }
	void dropPictures() {  // the textures are the machine's
		if (APP && APP->window)
			for (auto& p : pictures) if (p.second.img > 0) nvgDeleteImage(p.second.vg, p.second.img);  // the one that plays is the window's, the small ones the framebuffer's
		pictures.clear();
	}
	int picture(NVGcontext* vg, const std::string& n, unsigned tex, int w, int h) {
		Picture& p = pictures[n];
		if (p.tex == tex && p.w == w && p.h == h) return p.img;
		if (p.img > 0) nvgDeleteImage(p.vg, p.img);
		p.tex = tex, p.w = w, p.h = h, p.vg = vg;
		return p.img = tex ? nvglCreateImageFromHandleGL2(vg, tex, w, h, NVG_IMAGE_NODELETE | NVG_IMAGE_FLIPY) : 0;
	}
	/// What `n` of the page is, for its drawing (toile::Drawing::draw).
	int pictureOf(NVGcontext* vg, const std::string& n) {
		if (!image || n.compare(0, 6, "sylve:")) return 0;
		if (n == "sylve:live") return open_ ? toile::Drawing::OPEN : 0;
		int w = 0, h = 0;
		const unsigned tex = image->imageSmall(n.substr(6), w, h);
		return picture(vg, n, tex, w, h);
	}
	/// Before each picture of the window: the machine is told how large its image is here, `pixels` of the screen for one of the page.
	void watch(float pixels) {
		if (!image) return;
		float b[4];
		int w = 0, h = 0;
		const bool shown = broken.empty() && drawing.picture("sylve:live", b);
		if (shown) {
			const float k = pixels * std::min(1.f, std::min(1280.f / (b[2] * pixels), 720.f / (b[3] * pixels)));
			image->imageWant(std::max(16, int(std::lround(b[2] * k))), std::max(16, int(std::lround(b[3] * k))));
		}
		const bool there = shown && image->imageNow(w, h);
		if (there != open_) open_ = there, dirty = true;
		const double t = system::getTime();
		if (const uint32_t s = image->imageSerial(); s != smalls && t - smallsAt > 0.08) smalls = s, smallsAt = t, dirty = true;
	}
	/// The image that plays, under the page, cut to the shape of its place.
	void under(NVGcontext* vg, float unit) {
		float b[4];
		int w = 0, h = 0;
		if (!image || !open_ || !drawing.picture("sylve:live", b)) return;
		const unsigned tex = image->imageNow(w, h);
		const int img = tex ? picture(vg, "sylve:live", tex, w, h) : 0;
		if (img <= 0) return;
		const float k = std::max(b[2] / w, b[3] / h), W = w * k, H = h * k;
		nvgSave(vg);
		nvgScale(vg, unit, unit);
		nvgBeginPath(vg), nvgRect(vg, b[0] - 1.f, b[1] - 1.f, b[2] + 2.f, b[3] + 2.f);  // the page hides what is too much
		nvgFillPaint(vg, nvgImagePattern(vg, b[0] + (b[2] - W) / 2, b[1] + (b[3] - H) / 2, W, H, 0.f, img, 1.f)), nvgFill(vg);
		nvgRestore(vg);
	}

	bool fine(bool ok, const char* where) {
		if (ok) return true;
		broken = js.error;
		WARN("Page %s, %s: %s", name.c_str(), where, broken.c_str());
		H().notice(name + ": its page stopped, here is its panel", true);
		return false;
	}
	/// The same for a gesture, or a picture: what it did is lost, the page goes on. Ten pictures in a row, it stops.
	bool went(bool ok, const char* where) {
		if (ok) return true;
		WARN("Page %s, %s: %s", name.c_str(), where, js.error.c_str());
		return false;
	}
	/// The menu a way begins with, and the way without it. "app:" the menu of its name, "core:" the right click of PUSH CORE,
	/// "panel:USER > " what that button of its panel opens, "sound 3:" the sound of a track of FORET, "section 3:", "song 1:",
	/// "source 2:" those of appcore::Menus; none of them: its own right click.
	std::function<void()> door(std::string& way) {
		app::ModuleWidget* w = mw;
		const size_t c = way.find(':');
		const std::string d = c == std::string::npos ? "" : way.substr(0, c);
		if (d == "app") {
			const int64_t i = id;
			return way.erase(0, c + 1), [i] { machineMenu(i); };
		}
		if (d == "core") return way.erase(0, c + 1), [] { if (H().core && H().core->mw) H().core->mw->createContextMenu(); };
		if (d == "panel") {
			const size_t e = std::min(way.find(" > "), way.size());
			const std::string b = way.substr(c + 1, e - c - 1);
			appcore::Sheet* s = sheet;
			return way.erase(0, e + 3), [s, b] { if (s) s->sheetPress(b.c_str()); };
		}
		for (const char* k : {"sound", "section", "song", "source"})
			if (const int n = appcore::Spots::numbered(d.c_str(), k); n > 0) {
				appcore::Drums* drums = std::strcmp(k, "sound") ? nullptr : within<appcore::Drums>(w);
				return way.erase(0, c + 1), [w, k, n, drums] { if (drums) drums->drumSoundMenu(n - 1); else menuOf(w, k, n - 1); };
			}
		return [w] { w->createContextMenu(); };
	}
	bool act(std::string way, float v) {
		if (!mw) return false;
		const std::string whole = way;
		const bool wait = !way.compare(0, 4, "app:");  // the machine may go, this page with it: when the page has done what it was doing
		const std::function<void()> open = door(way);
		const bool can = Book(open).act(way, v, wait);
		if (wait && can) later.emplace_back(whole, v);
		return can;
	}
	void clicks() {
		std::vector<std::pair<std::string, float>> l;
		l.swap(later);
		for (auto& c : l) {
			if (!belongsTo(itemOf(id))) return;
			const std::function<void()> open = door(c.first);
			Book(open).act(c.first, c.second);
		}
	}
	/// The lists the window knows for a page: who plays its notes ("who"), whose notes it plays ("whom"), the machine a guest
	/// sits beside ("host"), the MIDI keyboard heard ("keys"), how it is ("keyhow"), who plays a part of CHANT ("parts0".."parts2"),
	/// where a line of its steps can be copied ("tunes:A").
	struct Choice {
		std::string name;
		bool on;
		std::function<void()> pick;
		std::string what;  // what it gets, "the melody"
	};
	std::vector<Choice> choices(const std::string& what) {
		std::vector<Choice> r;
		if (what == "keys") {
			r.push_back({"ANY KEYBOARD", keys::midi.empty(), [] { keys::midi.clear(); }, ""});
			r.push_back({"NONE", keys::midi == "-", [] { keys::midi = "-"; }, ""});
			for (const std::string& n : keys::inputs()) r.push_back({n, keys::midi == n, [n] { keys::midi = n; }, ""});
		}
		else if (what == "keyhow")
			for (bool own : {true, false}) r.push_back({own ? "AS PLAYED" : "IN THE SCALE", keys::asPlayed == own, [own] { keys::asPlayed = own; }, ""});
		else if (what == "host") {
			Item* me = H().find(id);
			const std::string now = me ? me->guestOf : "";
			const int64_t i = id;
			for (Item& h : H().items)
				if (me && h.id != id && !h.aux && H().takes(h, me->m->model->slug)) {
					const int64_t to = h.id;
					std::string reason;
					const auto& guest = me->m->model->slug;
					if (h.name == now && (guest == "Turing" || guest == "Keys" || guest == "Chords" || guest == "Steps")) {
						auto* target = dynamic_cast<Instrument*>(h.m);
						if (!target || target->linkVoices() <= 0) reason = "This host takes no notes";
						else {
							const auto& link = target->noteLink;
							if (link.ownerId() < 0) reason = "Note link off";
							else if (link.ownerId() != id) reason = "Another machine plays this host";
							else if (link.state() == core::NoteLink::Cable) reason = "Gate cable overrides notes";
							else if (link.state() == core::NoteLink::Pads) reason = "Release the host pad";
						}
					}
					r.push_back({h.name, h.name == now, [i, to] { H().seat(i, to); }, reason});
				}
			r.push_back({"Nobody", now.empty(), [i] { H().seat(i, -1); }, ""});
		}
		else if (!what.compare(0, 6, "tunes:") && steps) {  // the machines the phrase of that line can be written into; clicked, it is
			const std::string line = what.substr(6);
			for (const Item& h : H().items) {
				appcore::Steps* to = h.id != id && !h.aux ? within<appcore::Steps>(h.mw) : nullptr;
				if (!to) continue;
				for (const Tuned& t : kTuned) {
					if (lower(h.m->model->slug) != t.slug) continue;
					appcore::Sheet* s = within<appcore::Sheet>(h.mw);
					const std::string over = *t.line == 'T' ? string::f("T%d", s ? s->sheetElementNow() : 0) : t.line;
					r.push_back({h.name, false, [from = steps, line, to, over, cond = t.cond] { copyPhrase(from, line, to, over, cond); }, ""});
				}
			}
		}
		else if (what.size() == 6 && !what.compare(0, 5, "parts") && inst && inst->notesParts(-1) >= 0) {  // CHANT: "parts0" the melody, 1 its counter-melody, 2 the bass
			const int part = what[5] - '0';
			Instrument* me = inst;
			for (const noteway::Machine& o : noteway::machines()) {
				if (o.inst->model == me->model || o.inst->namedVoices() <= 0) continue;  // (29/12) ROSÉE, GRAINE too: by their name only
				// One that follows CHANT (MOD:FOLLOW, LINKS) plays its melody all the same: lit there, and it stops following
				// as soon as its parts are chosen here.
				Instrument* it = o.inst;
				const core::ModIn* mod = it->modGesture();
				const int parts = me->notesParts(o.id), from = noteway::place(me);
				const bool follows = mod && from >= 0 && mod->followFrom == from, on = ((parts >> part) & 1) || (follows && !part);
				const char* gets = "";
				me->notesTo(o.id, &gets);
				r.push_back({o.name, on, [me, it, on, part, parts, follows, to = o.id] {
					if (follows) {
						noteway::follow(it, -1);
						if (!part && !(parts & 1)) return;
						if (part && !(parts & 1) && it->namedVoices() > 1) me->askNotesPart(to, 0, true);  // its melody, by here now
					}
					me->askNotesPart(to, part, !on);
				}, gets ? gets : ""});
			}
		}
		else if (inst && (what == "who" || what == "whom")) {
			const bool mine = what == "whom";  // the notes are this machine's
			if (!mine && !noteway::takes(inst)) return r;  // only its own sequence, no receiver menu
			Instrument* me = inst;
			std::vector<Instrument*> play;
			std::vector<GuestTurn> stopGuests;
			if (!mine && me->linkVoices() > 0) {
				// Guests write directly into the host, without a FOLLOW route.
				for (const Item& i : H().items) {
					if (!i.aux) continue;
					auto* g = dynamic_cast<appcore::Small*>(i.m);
					const int side = i.m->leftExpander.moduleId == id ? 0 : i.m->rightExpander.moduleId == id ? 1 : -1;
					if (!g || side < 0) continue;
					if (side && i.m->model->slug != "Chords")
						if (Item* left = H().find(i.m->leftExpander.moduleId))
							if (H().takes(*left, i.m->model->slug)) continue;
					const int mode = g->guestMode(side);
					if (mode < 0) continue;
					const int64_t guestId = i.id;
					const bool on = mode != 2;
					const GuestTurn change(guestId, side, mode);
					if (on) stopGuests.push_back(change);
					r.push_back({i.name, on, [=] {
						if (!on && me->noteLink.ownerId() != -1 && me->noteLink.ownerId() != guestId)
							return H().notice("Another machine plays this host", true);
						GuestTurn::apply({change});
					}, "guest notes"});
				}
			}
			for (const noteway::Machine& o : noteway::machines()) {
				if (o.inst == me) continue;
				Instrument *from = mine ? me : o.inst, *to = mine ? o.inst : me;
				const char* gets = "";
				const bool on = noteway::way(from, to, &gets) != noteway::NONE;
				if (!on && !(noteway::takes(to) && noteway::joins(from, to) && (from->linkVoices() > 0 || from->notesRoom(to->id)))) continue;
				if (on) play.push_back(o.inst);
				Instrument* it = o.inst;
				r.push_back({o.name, on, [=] {
					if (!mine && !on)  // another one plays it from now on: those before stop
						for (const noteway::Machine& b : noteway::machines())
							if (b.inst != me && b.inst != it && noteway::way(b.inst, me) != noteway::NONE) noteway::tick(b.inst, me, false);
					if (!on) GuestTurn::apply(stopGuests);
					noteway::tick(mine ? me : it, mine ? it : me, !on);
				}, on && gets ? gets : ""});
			}
			r.insert(r.begin(), Choice{"Nobody", play.empty() && stopGuests.empty(), [=] {
				GuestTurn::apply(stopGuests);
				for (Instrument* p : play) noteway::tick(mine ? me : p, mine ? p : me, false);
			}, ""});
		}
		return r;
	}
	/// Where a word of the page is (pont.js, pageSpot), in the units of the page. `there`: seen; else the button that leads to it.
	bool where(const std::string& word, bool go, float out[4], bool& there) {
		if (!broken.empty()) return false;
		look();
		std::string& s = spots[(go ? "!" : "") + word];
		if (s.empty() && (!went(js.call("pageSpot", {js::arg(word), js::arg(go ? 1.0 : 0.0)}, &s), "spot") || s.empty())) s = "-";
		if (go) spots.clear();
		const std::string a = go ? std::string() : s;  // gone there: it is asked again
		if (a.size() < 2) return false;
		there = a[0] != '0';
		if (a[0] != 't') return drawing.box(std::atoi(a.c_str() + 1), out);  // "1" or "0" and the zone
		for (const char* end : {"", " \u25be"}) {  // "t" and the word: the button that says it
			const std::string t = a.substr(1) + end;
			const int z = drawing.saying(t);
			if (z >= 0 ? drawing.box(z, out) : drawing.find(t, out)) return true;
		}
		return false;
	}
	/// A piece of the drawing drawn again by itself: what is in the group of that id.
	void part(const std::string& id, const std::string& in) {
		const std::string what = id.compare(0, 4, "vif ") ? "id=\"" + id + "\"" : "class=\"vif\" data-k=\"" + id.substr(4) + "\"";
		for (size_t at = 0; (at = text.find(what, at)) != std::string::npos;) {
			const size_t open = text.find('>', at);
			if (open == std::string::npos) return;
			size_t end = open + 1;
			for (int deep = 1; deep > 0;) {  // to its own </g>
				const size_t shut = text.find("</g>", end), more = text.find("<g", end);
				if (shut == std::string::npos) return;
				if (more < shut && (text[more + 2] == ' ' || text[more + 2] == '>')) deep++, end = more + 2;
				else deep--, end = shut + 4;
			}
			if (!text.compare(open + 1, end - 4 - open - 1, in)) { at = end; continue; }  // as it was
			text.replace(open + 1, end - 4 - open - 1, in);
			at = open + 1 + in.size(), fresh = true;
		}
	}
	void look() {
		if (!fresh) return;
		drawing.read(text.data(), text.size()), fresh = false, dirty = true, spots.clear();
		static std::vector<std::string> told;
		for (const std::string& u : drawing.unknown)
			if (std::find(told.begin(), told.end(), u) == told.end()) told.push_back(u), WARN("Page %s: %s is not drawn", name.c_str(), u.c_str());
	}
	std::string table() {
		std::string o = "[";
		for (int n = 0; n < cells; n++) {
			appcore::SheetCell c;
			sheet->sheetCell(n, c);
			o += string::f("%s[%s,%s,%s,%d,%d,%.9g,%.9g,%.9g,%d,%d]", n ? "," : "", quoted(c.key).c_str(), quoted(c.name).c_str(), quoted(c.page).c_str(), c.enc, c.element, c.min, c.max, c.def, int(c.stepped), c.commonSlot);
		}
		return o + "]";
	}
	int target(int n) { return sheet && n >= 0 && n < cells ? sheet->sheetMod(n) : -1; }
	bool open(const Item& i, float high) {
		id = i.id, name = lower(i.m->model->slug), mw = i.mw, inst = dynamic_cast<Instrument*>(i.m);
		owner = mw;
		sheet = &wide, steps = within<appcore::Steps>(i.mw), image = within<appcore::Image>(i.mw);
		wide.bind(i.mw, inst);
		const auto num = [](const std::vector<js::Arg>& a, size_t k) { return k < a.size() ? a[k].n : 0.0; };
		const auto str = [](const std::vector<js::Arg>& a, size_t k) { return k < a.size() ? a[k].s : std::string(); };
		typedef const std::vector<js::Arg>& In;
		js.give("sylve", "now", [](In, js::Answer& o) { o.number(system::getTime() * 1000.0); });
		js.give("sylve", "draw", [this, str](In a, js::Answer&) { text = str(a, 0), fresh = true; });
		js.give("sylve", "part", [this, str](In a, js::Answer&) { part(str(a, 0), str(a, 1)); });
		js.give("sylve", "hint", [this, str](In a, js::Answer&) { hint = str(a, 0); });
		js.give("sylve", "hit", [this, num](In a, js::Answer& o) {
			look(), o.kind = js::Answer::LIST;
			for (int z : drawing.under(float(num(a, 0)), float(num(a, 1)))) o.list.push_back(z);
		});
		js.give("sylve", "value", [this, num](In a, js::Answer& o) { const size_t n = size_t(num(a, 0)); o.number(n < value.size() ? value[n] : 0.f); });
		js.give("sylve", "played", [this, num](In a, js::Answer& o) { const size_t n = size_t(num(a, 0)); o.number(n < played.size() ? played[n] : 0.f); });
		js.give("sylve", "marks", [this, num](In a, js::Answer& o) { const size_t n = size_t(num(a, 0)); o.number(n < marks.size() ? marks[n] : 0); });
		// what moves what: the sources of this machine, its links (a cell, a source, by how much), the settings of a source
		js.give("sylve", "linksUndo", [](In, js::Answer&) { appcore::undoWanted() = 1; });
		js.give("sylve", "linksPanel", [this, num](In a, js::Answer& o) {
			panel.tab = int(num(a, 0)), panel.source = int(num(a, 1)), panel.folded = num(a, 2) != 0;
			if (!panel.tab) panel.choice = -2;
			o.number(panel.choice);
		});
		js.give("sylve", "sources", [this](In, js::Answer& o) {
			for (int n = 0; n < int(mods.size()); n++) mods[n] = target(n);  // (a setting of the element chosen follows it)
			o.say(pageSources(id));
		});
		js.give("sylve", "links", [this](In, js::Answer& o) {
			o.say(pageLinks(id, [this](int target) {
				const auto k = std::find(mods.begin(), mods.end(), target);
				return k == mods.end() ? -1 : int(k - mods.begin());
			}));
		});
		js.give("sylve", "link", [this, num](In a, js::Answer&) { if (const int t = target(int(num(a, 0))); t >= 0) pageLink(id, t, int(num(a, 1)), float(num(a, 2)), int(num(a, 3)), num(a, 4) > 0.5); });
		js.give("sylve", "linkable", [this, num](In a, js::Answer& o) { o.number(target(int(num(a, 0))) >= 0 ? 1.0 : 0.0); });
		js.give("sylve", "source", [this, num](In a, js::Answer& o) { o.number(pageSource(id, int(num(a, 0)))); });
		js.give("sylve", "sets", [this, num](In a, js::Answer& o) { o.say(pageSourceSets(id, int(num(a, 0)))); });
		js.give("sylve", "sourceSet", [this, num](In a, js::Answer&) { pageSourceSet(id, int(num(a, 0)), int(num(a, 1)), float(num(a, 2)), num(a, 3) > 0.5); });
		js.give("sylve", "seveAct", [num, str](In a, js::Answer& o) { o.say(seveAsk(str(a, 0), str(a, 1), int(num(a, 2)))); });
		// a source armed on another page: its number here, the window of the page opens on it; over
		js.give("sylve", "armed", [this](In, js::Answer& o) { o.number(pageTakes(id)); });
		js.give("sylve", "disarm", [](In, js::Answer&) { disarm(); });
		// a curve of SÈVE, its values with commas between; drawn by hand; the whole page of SÈVE (-1: closed), what a curve moves in LINKS
		js.give("sylve", "seve", [num](In a, js::Answer& o) {
			std::string t;
			for (float v : seveCurve(int(num(a, 0)))) t += string::f("%s%.3f", t.empty() ? "" : ",", v);
			o.say(t);
		});
		js.give("sylve", "seveDraw", [num, str](In a, js::Answer&) {
			std::vector<float> v;
			std::istringstream in(str(a, 1));
			for (std::string x; std::getline(in, x, ',');) v.push_back(std::strtof(x.c_str(), nullptr));
			seveDraw(int(num(a, 0)), v);
		});
		js.give("sylve", "seveOpen", [num](In a, js::Answer&) { const int n = int(num(a, 0)); seve(n >= 0, n); });
		js.give("sylve", "seveLinks", [num](In a, js::Answer&) { linksOnSeve(math::clamp(int(num(a, 0)), 0, 15)); });
		js.give("sylve", "linksTab", [num](In a, js::Answer&) { linksOn(int(num(a, 0))); });
		js.give("sylve", "words", [this, num](In a, js::Answer& o) {
			char w[48] = {};
			if (sheet) sheet->sheetWords(int(num(a, 0)), float(num(a, 1)), w, sizeof(w));
			o.say(w);
		});
		js.give("sylve", "set", [this, num](In a, js::Answer&) {
			const int n = int(num(a, 0));
			const bool first = num(a, 2) > 0.5;
			if (linkArmed() && !linkTaken() && n >= 0 && size_t(n) < value.size()) {  // a source waits for its knob: how far this one goes is how much it moves it
				appcore::SheetCell c;
				sheet->sheetCell(n, c);
				if (c.max > c.min && pageArmed(id, target(n), (float(num(a, 1)) - value[n]) / (c.max - c.min), first)) return;
			}
			appcore::pageMixGesture = mixGesture;
			if (sheet) sheet->sheetSet(n, float(num(a, 1)), first);
			appcore::pageMixGesture = 0;
		});
		js.give("sylve", "end", [this](In, js::Answer&) { if (sheet) sheet->sheetEnd(); pageSourceEnd(); });
		js.give("sylve", "initialize", [this, num](In a, js::Answer&) {
			const int n = int(num(a, 0));
			if (!sheet || n < 0 || n >= int(value.size())) return;
			appcore::SheetCell c;
			sheet->sheetCell(n, c);
			appcore::pageMixGesture = mixGesture;
			if (c.max > c.min) sheet->sheetSet(n, c.def, num(a, 1) > 0.5);
			appcore::pageMixGesture = 0;
		});
		js.give("sylve", "menu", [this, num](In a, js::Answer&) { if (sheet) sheet->sheetMenu(int(num(a, 0)), num(a, 1) > 0.5); });
		js.give("sylve", "step", [this, num, str](In a, js::Answer&) {
			if (!steps) return;
			const size_t i = size_t(num(a, 1));
			steps->stepsWrite(str(a, 0).c_str(), int(i), str(a, 2), num(a, 3) > 0.5);
			if (const auto l = lines.find(str(a, 0)); l != lines.end() && i < l->second.steps.size())  // read again: what the machine did of it
				l->second.key = 0, l->second.steps[i].clear();
		});
		// the knobs set this step only from now on (-1: every step); one of them goes back to what the other steps have
		js.give("sylve", "lock", [this, num, str](In a, js::Answer&) { if (steps) steps->stepsLock(str(a, 0).c_str(), int(num(a, 1))); });
		js.give("sylve", "unlock", [this, num](In a, js::Answer&) { if (sheet) sheet->sheetUnlock(int(num(a, 0))); });
		js.give("sylve", "hear", [this, num, str](In a, js::Answer&) { hear(str(a, 0), int(num(a, 1)), int(num(a, 2))); });
		// a button of its panel, by its name ("GEN"); its state; one of the head of its sequence, by a word ("seq")
		js.give("sylve", "press", [this, str](In a, js::Answer& o) {
			const std::string w = str(a, 0);
			bool ok = sheet && sheet->sheetPress(w.c_str());
			if (!ok && (w == "UNDO" || w == "REDO")) appcore::undoWanted() = w == "REDO" ? 2 : 1, ok = true;  // no key of its own (SENTIER, SESSION, KNOBS): as Ctrl + Z
			o.number(ok ? 1.0 : 0.0);
		});
		js.give("sylve", "state", [this, str](In a, js::Answer& o) {
			const std::string w = str(a, 0);
			int state = -1;
			if (steps && (state = steps->stepsState(w.c_str())) >= 0) return o.number(state);
			if (w == "seq") return o.number(inst && inst->appSeqCan() ? !inst->app.seqOff.load() : -1);
			for (int n = 0, s = 0; sheet; n++) {
				const char* b = sheet->sheetButton(n, s);
				if (!b) break;
				if (w == b) return o.number(s);
			}
			o.number(-1.0);
		});
		js.give("sylve", "seq", [this, num, str](In a, js::Answer& o) {
			const std::string w = str(a, 0);
			const int to = int(num(a, 1));
			bool done = steps && steps->stepsDo(w.c_str(), to);
			if (!done && w == "seq" && inst && inst->appSeqCan()) {
				const bool on = to < 0 ? inst->app.seqOff.load() : to != 0;
				inst->app.ask(on ? core::AppLink::W_SEQON : core::AppLink::W_SEQOFF), done = true;
			}
			o.number(done);
		});
		// the scenes: "go", "now", "keep", "copy", "clear", "chain" (to another, -1: to none); the pattern of one of them
		js.give("sylve", "scene", [this, num, str](In a, js::Answer&) {
			core::EditorLink* l = link();
			const std::string w = str(a, 0);
			const int n = int(num(a, 1)), to = int(num(a, 2));
			if (n < 0 || n > 31) return;
			if (w == "chain") { if (l) l->chainScene(n, to); }
			else if (w == "copyTo") {
				if (!inst || to < 0 || to > 31) return;
				if (!inst->rackCopyFromHas()) return inst->rackCopySceneFrom(n, to);  // these keep the ask for their audio thread
				core::AppLink& x = inst->app;
				x.askScene(n, to, false);
			}
			else if ((w == "go" || w == "now") && inst && inst->appOpenBlank(n, w == "now")) return;
			else if (l) l->scene(w == "go" ? core::SC_GO : w == "now" ? core::SC_NOW : w == "keep" ? core::SC_STORE : w == "copy" ? core::SC_COPY : core::SC_CLEAR, n);
		});
		js.give("sylve", "again", [this, num](In a, js::Answer&) {
			if (inst) inst->app.ask(num(a, 0) ? core::AppLink::W_AGAIN_ONE : core::AppLink::W_AGAIN);
		});
		js.give("sylve", "pattern", [this, num, str](In a, js::Answer& o) {
			const std::string w = str(a, 0);
			if (!inst || !(inst->patternCan() & core::PC_PATTERN)) return o.number(0.0);
			inst->askPattern(w == "copy" ? core::PT_COPY : w == "paste" ? core::PT_PASTE : w == "double" ? core::PT_DOUBLE : core::PT_CLEAR, int(num(a, 1)), int(num(a, 2)));
			o.number(1.0);
		});
		// the lines of its right-click menu, by their way: what is there, a click on one, a knob set
		js.give("sylve", "lines", [this, str](In a, js::Answer& o) {
			std::string way = str(a, 0);
			if (!mw) return o.say("[]");
			const std::function<void()> open = door(way);
			o.say(Book(open).lines(way));
		});
		js.give("sylve", "line", [this, num, str](In a, js::Answer& o) { o.number(act(str(a, 0), float(num(a, 1))) ? 1.0 : 0.0); });
		// the eight settings of its band, as the hand put them: said, or kept in the session ("": those of its page)
		js.give("sylve", "band", [this, str](In a, js::Answer& o) {
			auto& all = H().bands;
			if (a.empty()) {
				const auto k = all.find(id);
				if (k != all.end()) o.say(k->second);
			}
			else if (const std::string w = str(a, 0); w.empty()) all.erase(id);
			else all[id] = w;
		});
		// whether a line of its menu, a button of its panel, is there: nothing is done (pageAudit)
		js.give("sylve", "can", [this, str](In a, js::Answer& o) {
			std::string w = str(a, 1);
			bool can = false;
			if (str(a, 0) == "line" && mw) {
				const std::function<void()> open = door(w);
				can = Book(open).act(w, 0.f, true);
			}
			else if (str(a, 0) == "press" && sheet)
				for (int n = 0, s = 0; !can; n++) {
					const char* b = sheet->sheetButton(n, s);
					if (!b) break;
					can = w == b;
				}
			o.number(can ? 1.0 : 0.0);
		});
		// a new one made by the machine, "GEN", or a near one, "MUTATE", where its panel has no button for it
		js.give("sylve", "gen", [this, str](In a, js::Answer& o) {
			if (str(a, 0) == "MUTATE")
				for (const appcore::More& m : wide.more)
					if (m.go && m.get() > 0.5f) return m.go(), o.number(1.0);
			const bool can = inst && inst->rackGenHas();
			if (can) inst->askRack(str(a, 0) == "MUTATE" ? core::RACKGEN_MUTATE : core::RACKGEN_GEN, random::u32());
			o.number(can ? 1.0 : 0.0);
		});
		// what a button of the page asks its machine by a word (appcore::Does), on element `n`: done or not, and what it says of it
		js.give("sylve", "act", [this, num, str](In a, js::Answer& o) {
			std::string said;
			if (name == "foret" && str(a, 0) == "findVoices")
				return o.say("1" + finderVoices(int(num(a, 2))));
			auto* d = dynamic_cast<appcore::Does*>(mw);
			appcore::pageMixGesture = mixGesture;
			const bool ok = d && d->appDo(str(a, 0).c_str(), str(a, 1).c_str(), int(num(a, 2)), said);
			appcore::pageMixGesture = 0;
			o.say(ok ? "1" + said : "0" + said);
		});
		// the element its panel edits (a track, a sound): set, 0 or more, and what it is now
		js.give("sylve", "element", [this, num](In a, js::Answer& o) {
			const int n = int(num(a, 0));
			if (sheet && n >= 0 && n != sheet->sheetElementNow()) sheet->sheetElement(n);
			o.number(sheet ? sheet->sheetElementNow() : 0);
		});
		// One::choices(): what is there, [name, on, what it gets] each; one of them clicked
		js.give("sylve", "list", [this, str](In a, js::Answer& o) {
			std::string l = "[";
			for (const Choice& c : choices(str(a, 0))) l += (l.size() > 1 ? ",[" : "[") + quoted(c.name.c_str()) + (c.on ? ",1," : ",0,") + quoted(c.what.c_str()) + "]";
			o.say(l + "]");
		});
		js.give("sylve", "pick", [this, num, str](In a, js::Answer&) {
			const std::vector<Choice> l = choices(str(a, 0));
			if (const size_t n = size_t(num(a, 1)); n < l.size()) l[n].pick();
		});
		js.give("sylve", "key", [](In, js::Answer&) { keyMenu(); });
		js.give("sylve", "freeze", [this, num](In a, js::Answer& o) {  // its loop played back, `a` bars; 0 = alive again; -1 = is it
			const int bars = int(num(a, 0));
			if (bars > 0) H().freeze(id, bars); else if (!bars) H().thaw(id);
			o.number(H().ice(id) ? 1.0 : 0.0);
		});
		for (const char* f : {"dom", "avant", name.c_str(), "apres", "liens", "actes", "pont"}) {
			std::string tree;
			if (!readFile(fileOf(f), tree)) return broken = std::string("no file ") + f, false;
			if (!fine(js.run(tree, f), f)) return false;
		}
		if (!fine(js.call("pageOpen", {js::arg(name), js::arg(double(high))}), "open")) return false;
		return settings(), broken.empty();
	}
	/// The values of the machine: another table, or something that moved. True: the page draws again.
	bool settings() {
		if (!sheet) return false;
		uint32_t k = 0;
		const int n = sheet->sheetCount(k);
		bool moved = false;
		if (n != cells || k != key || value.empty()) {
			cells = n, key = k, moved = true;
			value.assign(size_t(n), 0.f), played.assign(size_t(n), 0.f), marks.assign(size_t(n), 0);
			mods.assign(size_t(n), -1);
			for (int c = 0; c < n; c++) marks[c] = uint8_t(sheet->sheetValue(c, value[c], played[c])), mods[c] = sheet->sheetMod(c);
			std::string left;
			if (!fine(js.call("pageCells", {js::arg(table())}, &left), "settings")) return false;
			if (!left.empty()) INFO("Page %s: tied to nothing: %s", name.c_str(), left.c_str());
			left.clear();
			if (fine(js.call("pageWords", {}, &left), "words") && !left.empty()) INFO("Page %s: other words than the machine's: %s", name.c_str(), left.c_str());
			return true;
		}
		for (int c = 0; c < n; c++) {
			float v = 0.f, p = 0.f;
			const uint8_t b = uint8_t(sheet->sheetValue(c, v, p));
			if (b != marks[c]) marks[c] = b, moved = true;
			if (std::fabs(v - value[c]) > 1e-6f) value[c] = v, moved = true;
			if (std::fabs(p - played[c]) > 1e-3f * (1.f + std::fabs(p))) played[c] = p, moved = true;
		}
		return moved;
	}
	bool pattern() {
		if (!steps) return false;
		bool moved = false;
		if (const uint64_t p = steps->stepsPen(); p != pen) {  // what was played last: a click writes it
			pen = p, moved = true;
			std::string l;
			for (uint64_t n = p; n; n >>= 8) l += string::f("%s%d", l.empty() ? "" : ",", int(n & 0xFF) - 1);
			if (!fine(js.call("pagePen", {js::arg(l)}), "pen")) return false;
		}
		for (int n = 0; const char* l = steps->stepsLine(n); n++) {
			const uint32_t k = steps->stepsKey(l);
			if (!k) continue;  // nothing shown yet, or an ask on its way
			Line& was = lines[l];
			if (was.key == k) continue;
			std::vector<std::string> all;
			int length = 16, flags = 0;
			was.key = k, steps->stepsRead(l, all, length), moved = true;
			const std::string title = steps->stepsTitle(l, flags);
			was.steps.resize(all.size());
			std::string news = "[";  // only the steps that changed
			for (size_t i = 0; i < all.size(); i++)
				if (all[i] != was.steps[i]) news += string::f("%s[%d,", news.size() > 1 ? "," : "", int(i)) + all[i] + "]", was.steps[i] = all[i];
			if (!fine(js.call("pageLine", {js::arg(l), js::arg(news + "]"), js::arg(double(length)), js::arg(double(steps->stepsNote(l))), js::arg(title), js::arg(double(flags))}), "steps")) return false;
		}
		return moved;
	}
	/// A note of a line, `semi` over the root of the key; line "T": the drum `semi`. It sounds until the hand lets go.
	void hear(const std::string& line, int semi, int velocity) {
		const int low = line == "T" ? 36 : steps ? steps->stepsNote(line.c_str()) : -1, n = (low < 0 ? 60 : low) + semi;
		if (n < 0 || n > 127) return;
		if (keys::note(true, n, velocity)) struck.push_back(n), letAt = system::getTime() + 0.22;
	}
	void let() {
		struck.erase(std::remove_if(struck.begin(), struck.end(), [](int n) { return keys::note(false, n, 0); }), struck.end());  // the line was full: again at the next image
	}
	/// The key of the rack, the scenes of the machine.
	void around() {
		const core::Transport& t = core::Registry::get().transport;
		const int r = t.root.load(std::memory_order_relaxed), m = t.mood.load(std::memory_order_relaxed);
		if (r != root || m != mood) {
			root = r, mood = m;
			const theory::Scale& s = theory::mood(m);
			std::string l;
			for (int k = 0; k < s.size; k++) l += string::f("%s%d", k ? "," : "", s.semis[k]);
			if (!fine(js.call("pageTone", {js::arg(double(r)), js::arg(std::string(theory::noteName(r)) + " " + s.name), js::arg(l)}), "key")) return;
		}
		if (!inst) return;
		const core::PatternLink& p = inst->patterns;
		const int a = p.current.load(), b = p.queued.load();
		const uint32_t u = p.used.load();
		const core::EditorLink* l = link();
		bool moved = a != now || b != next || u != used;
		for (int k = 0; k < 32; k++) {
			const int c = l ? l->chainShown(k) : -1;
			if (c != chain[k]) chain[k] = c, moved = true;
		}
		if (!moved) return;
		now = a, next = b, used = u;
		std::string c;
		for (int k = 0; k < 32; k++) c += string::f("%s%d", k ? "," : "", chain[k]);
		fine(js.call("pageScenes", {js::arg(double(a)), js::arg(double(b)), js::arg(double(u)), js::arg(c)}), "scenes");
	}
	void frame(float high, bool held) {
		if (!broken.empty()) return;
		seen = system::getTime();
		around();
		if (!broken.empty()) return;
		bool moved = settings();
		moved = pattern() || moved;
		if (!broken.empty()) return;
		const core::Transport& t = core::Registry::get().transport;
		const bool play = t.running.load(std::memory_order_relaxed);
		int step = -1;
		if (play && steps) {  // each line where it is, of its own length; the first that plays says it for the page
			std::string at;
			for (int n = 0; const char* l = steps->stepsLine(n); n++) {
				const int s = steps->stepsPlaying(l);
				if (step < 0) step = s;
				at += string::f(n ? ",%d" : "%d", s);
			}
			if (at != places && !fine(js.call("pagePlays", {js::arg(places = at)}), "place")) return;
		}
		if (went(js.call("pageFrame", {js::arg(double(high)), js::arg(play ? 1.0 : 0.0), js::arg(double(step)), js::arg(moved ? 1.0 : 0.0)}), "frame")) faults = 0;
		else if (++faults > 9) fine(false, "frame");
		look();
	}
};

struct Pages : widget::OpaqueWidget, appcore::Spots {
	/// What is painted once, and kept until the page draws again.
	struct Canvas : widget::Widget {
		Pages* p = nullptr;
		void draw(const DrawArgs& a) override { p->paint(a.vg); }
	};
	widget::FramebufferWidget* fb;
	Canvas* canvas;
	std::map<int64_t, std::unique_ptr<One>> kept;
	toile::Shades shades;
	int over = -1;
	int64_t shown = -1, by = -1;  // the page painted, the one the button went down on
	math::Vec mouse, pressed;
	bool twice = false, held = false;
	bool inside = false;  // the mouse is on it: what it says of what is under is written at the foot of the window
	double at = 0.0;
	bool every = false;  // the wall is open: they are all kept
	static constexpr size_t kKept = 6;

	widget::Widget* panel;
	Pages() {
		addChild(fb = new widget::FramebufferWidget);
		fb->dirtyOnSubpixelChange = false;
		fb->addChild(canvas = new Canvas), canvas->p = this;
		addChild(panel = createLinkPanel());
		panel->hide();
	}
	/// As wide as its place; a place too low for the least height of a page makes it smaller, whole, in the middle: its
	/// bottom, and the lists that open there, went under the deck.
	float unit() const { return std::min(box.size.x / kWide, box.size.y / kLow); }
	float left() const { return std::max(0.f, std::floor((box.size.x - kWide * unit()) / 2.f)); }
	math::Vec in(math::Vec p) const { return p.minus(math::Vec(left(), 0.f)); }  // from the place to the page
	float high() const { return math::clamp(box.size.y / std::max(unit(), 0.01f), kLow, kHigh); }
	/// The one seen the longest time ago goes.
	void drop() {
		kept.erase(std::min_element(kept.begin(), kept.end(), [](const auto& a, const auto& b) { return a.second->seen < b.second->seen; }));
	}
	/// The page of a machine, opened if it was not.
	One* page(const Item& i) {
		auto k = kept.find(i.id);
		if (k != kept.end() && !k->second->belongsTo(&i)) {
			if (by == i.id) held = false;
			kept.erase(k);
			k = kept.end();
		}
		if (k == kept.end()) {
			if (!every && kept.size() >= kKept) drop();
			k = kept.emplace(i.id, std::make_unique<One>()).first;
			const double t0 = system::getTime();
			k->second->seen = t0;
			k->second->open(i, high());
			INFO("Page %s: open in %.0f ms, %.1f MB", k->second->name.c_str(), 1000.0 * (system::getTime() - t0), k->second->js.memory() / 1048576.0);
		}
		return k->second.get();
	}
	One* one() {
		Item* i = asked();
		return i && i->mw ? page(*i) : nullptr;
	}
	/// The page a gesture is for: another one may have come since the button went down (a key, the Push, a button that opens SÈVE).
	One* hand() {
		if (!held) return one();
		const auto k = kept.find(by);
		return k == kept.end() || !k->second->belongsTo(itemOf(by)) ? nullptr : k->second.get();
	}
	void paint(NVGcontext* vg) {
		if (One* o = one()) ink(vg, o, unit(), over);
	}
	void ink(NVGcontext* vg, One* o, float unit, int over) {
		kit::font(vg, true);
		std::shared_ptr<window::Font> f = APP->window->loadFont(asset::system("machines/res/fonts/BarlowSemiCondensed-SemiBold.ttf"));
		if (!f) return;
		if (APP->window->uiFont) nvgAddFallbackFontId(vg, f->handle, APP->window->uiFont->handle);  // the small signs Barlow has not
		nvgScale(vg, unit, unit);
		o->drawing.draw(vg, f->handle, shades, over, [o, vg](const std::string& n) { return o->pictureOf(vg, n); });
	}
	void draw(const DrawArgs& a) override {
		if (One* o = one()) {
			nvgSave(a.vg);
			nvgTranslate(a.vg, left(), 0.f);
			o->under(a.vg, unit());
			nvgRestore(a.vg);
		}
		OpaqueWidget::draw(a);
	}
	void step() override {
		for (auto k = kept.begin(); k != kept.end();) {  // the machine is gone, or another session has one of that number
			One& o = *k->second;
			if (!o.later.empty()) o.clicks();
			if (!o.belongsTo(itemOf(k->first))) {
				if (by == k->first) held = false;
				k = kept.erase(k);
				continue;
			}
			if (!o.struck.empty() && !held && system::getTime() > o.letAt) o.let();
			++k;
		}
		const math::Vec size(kWide * unit(), box.size.y);
		fb->box.pos.x = left();
		if (!(fb->box.size.x == size.x && fb->box.size.y == size.y)) fb->box.size = canvas->box.size = size, fb->setDirty();
		One* active = visible ? one() : nullptr;
		if (One* o = active) {
			o->frame(high(), held);
			o->watch(unit() * APP->window->pixelRatio);
			if (o->id != shown) shown = o->id, over = -1, o->dirty = true;
			if (o->dirty) o->dirty = false, fb->setDirty();
		}
		// Just below the one-line header. Native pixels keep the lists readable on a short screen.
		const float y = 142.f * unit();
		const float h = std::min(std::max(188.f, 300.f * unit()), box.size.y - y);
		panel->box = math::Rect(math::Vec(16.f * unit(), y), math::Vec(box.size.x - 32.f * unit(), std::max(0.f, h)));
		showLinkPanel(panel, active ? active->id : -1, active && active->broken.empty() ? &active->panel : nullptr);
		if (!every && kept.size() > kKept && !held) drop();  // the wall has just closed: one at an image
		OpaqueWidget::step();
	}
	// --- the help, the robot
	bool shows(const char* word, math::Rect& out, bool go, bool wanted) {
		One* o = isVisible() ? one() : nullptr;
		float r[4];
		bool there = false;
		if (!o || !o->where(word, go, r, there) || there != wanted) return false;
		return place(this, math::Rect(math::Vec(r[0], r[1]).mult(unit()).plus(math::Vec(left(), 0.f)), math::Vec(r[2], r[3]).mult(unit())), out);
	}
	bool spot(const char* word, math::Rect& out) override { return shows(word, out, false, true); }
	bool elsewhere(const char* word, math::Rect& out, bool go) override {
		if (!shows(word, out, false, false)) return false;
		if (go) shows(word, out, true, false);
		return true;
	}
	// --- the mouse
	void tell(const char* what, math::Vec p, float wheel = 0.f) {
		One* o = hand();
		if (!o || !o->broken.empty()) return;
		if (!std::strcmp(what, "pointerdown") || !std::strcmp(what, "contextmenu"))
			o->mixGesture = appcore::nextMixGesture();
		else if (!std::strcmp(what, "wheel"))
			o->mixGesture = 0;
		const float u = 1.f / std::max(unit(), 0.01f);
		const math::Vec q = in(p).mult(u);
		o->look();
		const int z = o->drawing.at(q.x, q.y);
		const int m = APP->window->getMods(), keys = (m & GLFW_MOD_SHIFT ? 1 : 0) | (m & RACK_MOD_CTRL ? 2 : 0) | (m & GLFW_MOD_ALT ? 4 : 0);
		o->went(o->js.call("pageMouse", {js::arg(what), js::arg(double(q.x)), js::arg(double(q.y)), js::arg(z >= 0 ? std::to_string(z) : std::string()), js::arg(double(keys)), js::arg(double(wheel))}), what);
	}
	math::Vec here() { return APP->scene->getMousePos().minus(getAbsoluteOffset(math::Vec())); }
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
		if (e.button == GLFW_MOUSE_BUTTON_LEFT) {
			const double now = system::getTime();
			twice = now - at < 0.35 && e.pos.minus(pressed).norm() < 6.f, at = twice ? 0.0 : now, pressed = e.pos;
			const Item* i = asked();
			if (One* o = hand()) o->let();  // the chord of the click before: two of them would be heard, and written, as one
			by = i ? i->id : -1, held = true, tell("pointerdown", e.pos);
		}
		else if (e.button == GLFW_MOUSE_BUTTON_RIGHT) tell("contextmenu", e.pos);
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (!held || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (here().minus(pressed).norm() > 6.f) twice = false, at = 0.0;  // dragged: neither half of a double click
		tell("pointermove", here());
	}
	void onDragEnd(const DragEndEvent& e) override {
		if (!held || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		tell("pointerup", here());
		if (twice) twice = false, tell("dblclick", pressed);
		held = false;
	}
	void onHover(const HoverEvent& e) override {
		OpaqueWidget::onHover(e);
		if (panel->visible && panel->box.contains(e.pos)) {
			if (over >= 0) over = -1, fb->setDirty();
			inside = false;
			return;
		}
		mouse = e.pos, inside = true;
		if (held) return;
		One* o = one();
		if (!o) return;
		const math::Vec q = in(e.pos).div(std::max(unit(), 0.01f));
		const int z = o->drawing.at(q.x, q.y);
		if (z != over) over = z, fb->setDirty(), tell("pointermove", e.pos);
		const toile::Hand h = o->drawing.hand(z);
		cursor(h == toile::HAND_UP_DOWN ? 1 : h == toile::HAND_SIDEWAYS ? 2 : 0);
	}
	void onLeave(const LeaveEvent& e) override {
		inside = false;
		if (over >= 0) over = -1, fb->setDirty();
		OpaqueWidget::onLeave(e);
	}
	void onHoverScroll(const HoverScrollEvent& e) override {
		if (panel->visible && panel->box.contains(e.pos)) {
			OpaqueWidget::onHoverScroll(e);
			return;
		}
		tell("wheel", mouse, -2.f * (e.scrollDelta.y != 0.f ? e.scrollDelta.y : e.scrollDelta.x));  // a notch: 50 here, 100 in a browser
		e.consume(this);
	}
	void onHoverKey(const HoverKeyEvent& e) override {
		OpaqueWidget::onHoverKey(e);
		if (e.isConsumed() || (e.action != GLFW_PRESS && e.action != GLFW_REPEAT)) return;
		const char* k = e.key == GLFW_KEY_DELETE ? "Delete" : e.key == GLFW_KEY_BACKSPACE ? "Backspace" : e.key == GLFW_KEY_PAGE_UP ? "PageUp" : e.key == GLFW_KEY_PAGE_DOWN ? "PageDown" : e.key == GLFW_KEY_ESCAPE ? "Escape" : nullptr;
		One* o = k ? one() : nullptr;
		if (!o) return;
		o->went(o->js.call("pageKey", {js::arg(k), js::arg(e.mods & GLFW_MOD_SHIFT ? 1.0 : 0.0)}), k);
		e.consume(this);
	}
	/// A value typed on the page: the keys are its, until Enter, Escape or a click elsewhere.
	bool types() {
		One* o = visible && APP->event->getSelectedWidget() == this ? one() : nullptr;
		std::string yes;
		return o && o->broken.empty() && o->went(o->js.call("pageTypes", {}, &yes), "type") && yes == "1";
	}
	void key(const std::string& k) {
		if (One* o = one(); o && o->broken.empty()) o->went(o->js.call("pageKey", {js::arg(k), js::arg(0.0)}), "key"), o->look();
	}
	void onDeselect(const DeselectEvent& e) override {
		OpaqueWidget::onDeselect(e);
		if (One* o = visible ? one() : nullptr; o && o->broken.empty()) o->went(o->js.call("pageTyped", {}), "type"), o->look();
	}
	/// Files dropped on a page: its machine takes them, as on its panel (left or right as they fell, over none of its parts).
	void onPathDrop(const PathDropEvent& e) override {
		if (Item* i = asked(); i && i->mw) {
			PathDropEvent to = e;
			float across = e.pos.x / std::max(box.size.x, 1.f);
			if (One* o = one(); o && o->broken.empty()) {  // (29/12) two places on the page (A over B, BLEND of ATELIER): the one it fell on
				const math::Vec q = in(e.pos).mult(1.f / std::max(unit(), 0.01f));
				std::string where;
				if (o->went(o->js.call("pageDrop", {js::arg(double(q.x)), js::arg(double(q.y))}, &where), "drop") && !where.empty())
					across = std::strtof(where.c_str(), nullptr);
			}
			to.pos = math::Vec(across * i->mw->box.size.x, -1.f);
			i->mw->onPathDrop(to);
		}
		e.stopPropagating();
	}
	void onContextDestroy(const ContextDestroyEvent& e) override {
		shades.clear(APP->window->fbVg);
		for (auto& k : kept) k.second->dropPictures();
		OpaqueWidget::onContextDestroy(e);
	}
};
static Pages* pages_ = nullptr;

/// A machine has its page, and it did not stop.
static bool paged(const Item* i) {
	if (!pages_ || !i || !i->m || !i->m->model || !i->mw) return false;
	const std::string n = lower(i->m->model->slug);
	static std::map<std::string, bool> has;  // a file looked for once
	const auto f = has.find(n);
	if (!(f == has.end() ? has.emplace(n, system::exists(fileOf(n))).first : f)->second) return false;
	const auto k = pages_->kept.find(i->id);
	return k == pages_->kept.end() || !k->second->belongsTo(i) || k->second->broken.empty();
}

/// Every machine at once, its page reduced: the page of the normal view, not another one. A click opens it in large. One of
/// them is opened, or made again, at an image, and each at most five times a second; closed, nothing goes on and the last
/// six pages are kept, as before. A machine without a page shows its panel.
struct Wall : ui::ScrollWidget {
	static constexpr float kName = 26.f, kGap = 12.f, kLeast = 240.f;
	static constexpr double kEvery = 0.2;
	struct Tile : widget::OpaqueWidget, appcore::Spots {
		struct Canvas : widget::Widget {
			Tile* t = nullptr;
			void draw(const DrawArgs& a) override { t->paint(a.vg); }
		};
		int64_t id = -1;
		double at = 0.0;  // made last
		bool hover = false;
		widget::FramebufferWidget* fb;
		Canvas* canvas;
		Tile() {
			addChild(fb = new widget::FramebufferWidget);
			fb->dirtyOnSubpixelChange = false;
			fb->addChild(canvas = new Canvas), canvas->t = this;
		}
		One* open() const {
			const auto k = pages_->kept.find(id);
			return k == pages_->kept.end() || !k->second->belongsTo(itemOf(id)) || !k->second->broken.empty() ? nullptr : k->second.get();
		}
		float unit() const { return fb->box.size.x / kWide; }
		void paint(NVGcontext* vg) {
			if (One* o = open()) pages_->ink(vg, o, unit(), -1);
		}
		/// "page RACINE".
		bool spot(const char* word, math::Rect& out) override {
			const Item* i = H().find(id);
			return i && same(word, ("page " + i->name).c_str()) && place(this, box.zeroPos(), out);
		}
		void onEnter(const EnterEvent&) override { hover = true; }
		void onLeave(const LeaveEvent&) override { hover = false; }
		void onButton(const ButtonEvent& e) override {
			OpaqueWidget::onButton(e);
			if (!kit::mine(this, e) || e.action != GLFW_PRESS) return;
			if (e.button == GLFW_MOUSE_BUTTON_RIGHT) machineMenu(id);
			else if (e.button == GLFW_MOUSE_BUTTON_LEFT) select(id), rackView(false);
		}
		/// Files dropped on it: as on its page.
		void onPathDrop(const PathDropEvent& e) override {
			if (Item* i = H().find(id); i && i->mw) {
				PathDropEvent to = e;
				to.pos = math::Vec(e.pos.x / std::max(box.size.x, 1.f) * i->mw->box.size.x, -1.f);
				i->mw->onPathDrop(to);
			}
			e.stopPropagating();
		}
		/// Its panel, whole, in the middle of `r`.
		void panel(const DrawArgs& a, app::ModuleWidget* mw, math::Rect r) {
			const math::Vec s = mw->box.size;
			const float k = std::min(r.size.x / std::max(s.x, 1.f), r.size.y / std::max(s.y, 1.f));
			DrawArgs p = a;
			p.clipBox = mw->box.zeroPos();
			nvgSave(a.vg);
			nvgTranslate(a.vg, r.pos.x + (r.size.x - s.x * k) / 2.f, r.pos.y + (r.size.y - s.y * k) / 2.f);
			nvgScale(a.vg, k, k);
			mw->draw(p);
			mw->drawLayer(p, 1);
			nvgRestore(a.vg);
		}
		void draw(const DrawArgs& a) override {
			const Item* i = H().find(id);
			if (!i || !i->mw) return;
			const bool on = id == current();
			const math::Rect r = fb->box;
			kit::box(a.vg, box.zeroPos(), kit::hex(hover ? kit::kHover : kit::kRaised), 6.f);
			kit::dot(a.vg, math::Vec(13.f, kName / 2.f), 4.f, i->color);
			kit::text(a.vg, 24.f, kName / 2.f + 0.5f, i->name, 14.f, kit::hex(on ? kit::kAccent : kit::kText), NVG_ALIGN_LEFT, true, box.size.x - 60.f);
			if (!i->core && i->ch.index >= 0) kit::text(a.vg, box.size.x - 10.f, kName / 2.f + 0.5f, string::f("%d", i->ch.index + 1), 13.f, kit::hex(kit::kDim), NVG_ALIGN_RIGHT, true);  // its channel
			if (One* o = open()) {
				nvgSave(a.vg);
				nvgTranslate(a.vg, r.pos.x, r.pos.y);
				o->under(a.vg, unit());
				nvgRestore(a.vg);
				OpaqueWidget::draw(a);
			}
			else if (!paged(i)) kit::box(a.vg, r, kit::hex(kit::kGround), 0.f), panel(a, i->mw, r);
			else kit::box(a.vg, r, kit::hex(kit::kGround), 0.f);  // its turn comes
			if (on || hover) kit::frame(a.vg, box.zeroPos(), kit::hex(on ? kit::kAccent : kit::kDim), 6.f, on ? 2.f : 1.f);
		}
	};
	std::vector<Tile*> tiles;
	size_t turn = 0;

	void lay(const std::vector<Item*>& all) {
		while (tiles.size() < all.size()) tiles.push_back(new Tile), container->addChild(tiles.back());
		while (tiles.size() > all.size()) {
			Tile* t = tiles.back();
			tiles.pop_back(), container->removeChild(t);
			delete t;
		}
		const int n = int(all.size());
		if (!n) return;
		const float shape = pages_->high() / kWide;
		const auto wide = [&](int cols) { return (box.size.x - kGap) / float(cols) - kGap; };
		int cols = 1;  // the least that shows them all; too small to be read, they scroll
		while (cols < n && kGap + float((n + cols - 1) / cols) * (wide(cols) * shape + kName + kGap) > box.size.y) cols++;
		while (cols > 1 && wide(cols) < kLeast) cols--;
		const float w = std::floor(std::max(80.f, std::min(wide(cols), (box.size.y - 2.f * kGap - kName) / shape))), h = std::floor(w * shape);
		const float x = std::max(kGap, std::floor((box.size.x - float(cols) * (w + kGap) + kGap) / 2.f));
		for (int k = 0; k < n; k++) {
			Tile* t = tiles[size_t(k)];
			if (t->id != all[size_t(k)]->id) t->id = all[size_t(k)]->id, t->at = 0.0, t->fb->setDirty();
			t->box = math::Rect(math::Vec(x + float(k % cols) * (w + kGap), kGap + float(k / cols) * (h + kName + kGap)), math::Vec(w, h + kName));
			t->fb->box.pos = math::Vec(0.f, kName);
			if (!(t->fb->box.size.x == w && t->fb->box.size.y == h)) t->fb->box.size = t->canvas->box.size = math::Vec(w, h), t->fb->setDirty();
		}
	}
	/// One of those in sight whose time has come: opened, or made again.
	void next() {
		const double now = system::getTime();
		const math::Rect sight(offset, box.size);
		for (Tile* t : tiles)  // the image of LUCIOLE: asked for at each frame
			if (One* o = t->open(); o && o->image && sight.intersects(t->box)) o->watch(t->unit() * APP->window->pixelRatio);
		for (size_t k = 0; k < tiles.size(); k++) {
			const size_t n = (turn + k) % tiles.size();
			Tile* t = tiles[n];
			if (now - t->at < kEvery || !sight.intersects(t->box)) continue;
			const Item* i = H().find(t->id);
			if (!paged(i)) continue;
			One* o = t->open();
			if (!o) {  // seen at the next image
				pages_->page(*i), t->at = 0.0, turn = n;
				return;
			}
			o->frame(pages_->high(), false), t->at = now, turn = (n + 1) % tiles.size();
			if (o->dirty) o->dirty = false, t->fb->setDirty();
			return;
		}
	}
	void step() override {
		if (!pages_) return ScrollWidget::step();
		if (visible) {
			std::vector<Item*> all;
			for (Item& i : H().items) if (i.mw) all.push_back(&i);
			pages_->every = true;
			lay(all), next();
		}
		else if (pages_->every) {
			lay({}), turn = 0;
			pages_->every = false, pages_->shown = -1;  // the normal view paints its own again
		}
		ScrollWidget::step();
	}
};

widget::Widget* createPages() { return pages_ = new Pages; }
widget::Widget* createWall() { return new Wall; }
bool pageHere() { return !H().panels && paged(asked()); }
bool pageEscape() {
	One* o = pages_ && pages_->visible ? pages_->one() : nullptr;
	std::string shut;
	return o && o->broken.empty() && o->went(o->js.call("pageShut", {}, &shut), "Escape") && shut == "1";
}
std::string pageHint() {
	One* o = pages_ && pages_->visible && pages_->inside ? pages_->one() : nullptr;
	return o && o->broken.empty() ? o->hint : std::string();
}
std::string pageAsk(const char* what) {
	One* o = pages_ && pages_->visible ? pages_->one() : nullptr;
	std::string said;
	if (!o || !o->broken.empty()) return o ? "broken: " + o->broken : std::string("no page");
	return o->went(o->js.call(what, {}, &said), what) ? said : "broken: " + o->broken;
}
bool pageKeys(const widget::Widget::HoverKeyEvent& e) {
	if (!pages_ || e.action == GLFW_RELEASE) return false;
	if (!pages_->types()) {
		// A page can change the mixer, routing or a macro. Its own Undo button
		// only knows the instrument. Keep Ctrl+Z chronological over the page too.
		if (!pages_->visible || !pages_->inside || seveOpen() || linksOpen() || arrangementOpen()) return false;
		const int mods = e.mods & (RACK_MOD_CTRL | GLFW_MOD_SHIFT | GLFW_MOD_ALT | GLFW_MOD_SUPER);
		const bool z = e.keyName.empty() ? e.key == GLFW_KEY_Z : e.keyName == "z" || e.keyName == "Z";
		const bool y = e.keyName.empty() ? e.key == GLFW_KEY_Y : e.keyName == "y" || e.keyName == "Y";
		const bool undo = z && mods == RACK_MOD_CTRL;
		const bool redo = (z && mods == (RACK_MOD_CTRL | GLFW_MOD_SHIFT)) || (y && mods == RACK_MOD_CTRL);
		if (!undo && !redo) return false;
		if (e.action != GLFW_PRESS) return true;
		undoLast(redo);
		return true;
	}
	const char* k = e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER ? "Enter" : e.key == GLFW_KEY_TAB ? "Tab" : e.key == GLFW_KEY_ESCAPE ? "Escape" : e.key == GLFW_KEY_BACKSPACE ? "Backspace" : nullptr;
	if (k) pages_->key(k);
	return true;  // a letter plays nothing behind
}
bool pageText(uint32_t codepoint) {
	if (!pages_ || !pages_->types()) return false;
	if (codepoint >= 32 && codepoint < 127) pages_->key(std::string(1, char(codepoint)));
	return true;
}
void pagesClose() { if (pages_) pages_->kept.clear(); }
}  // namespace shell
