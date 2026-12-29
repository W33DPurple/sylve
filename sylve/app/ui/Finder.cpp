// "Find a sound" (Ctrl+F): the sound files of the disk (../engine/SoundMap.hpp), by a word, by a kind, or on a map
// where the sounds that are alike are side by side. One click = heard, over the music (../engine/Audition.hpp);
// Enter or two clicks = put on the machine shown, at the place its panel shows (Instrument::takeSound).
#include "Kit.hpp"
#include "Shell.hpp"
#include "../engine/Audition.hpp"
#include "../engine/SoundMap.hpp"
#include "../host/Host.hpp"
#include "../../src/core/AppSpot.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/machines/foret/Samples.hpp"
#include "../../src/machines/foret/Scale.hpp"
#include "../../src/plugin.hpp"
#include <osdialog.h>
#include <algorithm>

namespace foret {  // instruments/SampleFolders.cpp
std::string sampleDocumentsFolder();
std::string sampleProgramDataFolder();
}  // namespace foret

namespace shell {
using namespace kit;
using appeng::Audition;
using appeng::FoundSound;
using appeng::SoundBook;
using appeng::SoundMap;
using host::Host;
using host::Item;

namespace {
Host& H() { return host::get(); }
Instrument* machine(int64_t id) {
	Item* i = H().find(id);
	return i ? dynamic_cast<Instrument*>(i->m) : nullptr;
}
bool isDecks(const Item& i) { return i.m && i.m->model && i.m->model->slug == "Confluence"; }
bool takes(const Item& i) {
	auto* m = dynamic_cast<Instrument*>(i.m);
	return isDecks(i) || (m && m->takesSound());
}

const uint32_t kTint[appeng::kSoundKinds] = {0xE8543F, 0xE89A3C, 0xF0D060, 0xA9C84F, 0x8F6BE0, 0x4FA3E0, 0xE87FB0, 0x4FD0C0, 0x5FBF6B, 0xA3967F};
constexpr int kDeckCount = 4;
constexpr float kRow = 24.f, kListW = 316.f;

std::string onlyFolder;  // tests: this one and no other
std::string noteName(int n) {
	static const char* const k[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
	return string::f("%s%d", k[n % 12], n / 12 - 1);
}
std::string mine() { return foret::sampleUserRoot(foret::sampleDocumentsFolder()); }
/// The folders the machines look in (Foret.cpp, Graine.cpp).
std::vector<SoundMap::Root> roots() {
	if (!onlyFolder.empty()) return {{onlyFolder, false}};
	std::vector<SoundMap::Root> r;
	for (const std::string& p : {mine(), asset::user("PushRack/Samples"), asset::user("PushRack/Slices"), asset::user(foret::kAtelierFolder), asset::plugin(pluginInstance, "res/samples")})
		if (!p.empty()) r.push_back({p, false});
	const std::string live = foret::sampleAbletonRoot(foret::sampleProgramDataFolder());
	if (!live.empty()) r.push_back({live, true});
	return r;
}
void readFolders() {
	system::createDirectories(asset::user("PushRack"));
	SoundMap::get().open(asset::user("PushRack/sounds.txt"), roots());
}

struct Words : Field {
	std::function<bool(int key, int mods, bool again)> key;
	Fn changed;
	void onSelectKey(const SelectKeyEvent& e) override {
		if ((e.action == GLFW_PRESS || e.action == GLFW_REPEAT) && key && key(e.key, e.mods & RACK_MOD_MASK, e.action == GLFW_REPEAT)) return e.consume(this);
		Field::onSelectKey(e);
	}
	void onSelectText(const SelectTextEvent& e) override {
		if (text.empty() && e.codepoint == ' ') return e.consume(this);  // it was PLAY / STOP
		Field::onSelectText(e);
	}
	void onChange(const ChangeEvent& e) override { if (changed) changed(); }
};

/// A kind: its colour is that of its points on the map.
struct KindBtn : Btn {
	void draw(const DrawArgs& a) override {
		Btn::draw(a);
		if (!(lit && lit())) kit::box(a.vg, Rect(Vec(6, box.size.y - 4), Vec(box.size.x - 12, 2)), tint, 1.f);
	}
};

// Files stay in SoundBook. The virtual rows after them only exist for FORET.
constexpr const char* groups[] = {"ANALOG", "SYNTH", "SAMPLES"};
int kindOfDrum(int sf) {
	using namespace appeng;
	switch (sf) {
		case foret::SF_KICK: return SK_KICK;
		case foret::SF_CLAP: case foret::SF_SNARE: return SK_SNARE;
		case foret::SF_CH: case foret::SF_OH: return SK_HAT;
		case foret::SF_BASS: return SK_BASS;
		case foret::SF_FX: return SK_FX;
		case foret::SF_TONAL: return SK_OTHER;
		default: return SK_PERC;
	}
}

struct Finder : widget::OpaqueWidget, appcore::Spots {
	/// The points of the map, drawn again only when they change.
	struct Points : widget::Widget {
		Finder* of = nullptr;
		void draw(const DrawArgs& a) override { of->cloud(a.vg); }
	};

	std::shared_ptr<const SoundBook> book = std::make_shared<SoundBook>();
	std::vector<int> found;      // what the words and the kind leave, in the order of the list
	std::vector<uint8_t> in;     // the same, by sound
	bool drums = false;
	int source = -1;
	std::vector<Btn*> sources;
	std::vector<FoundSound> voices;
	int files() const { return int(book->s.size()); }
	const FoundSound& sound(int i) const { return i < files() ? book->s[i] : voices[i - files()]; }
	int kind = -1;               // -1 = all
	std::string like;            // the sounds like this one alone
	std::string path;            // the sound chosen
	int sel = -1;                // the same, in the book
	float roll = 0.f;            // rows above the list
	int row = -1, point = -1;    // under the mouse
	float grab = 0.f;            // the bar of the list, dragged
	float zoom = 1.f;
	Vec look = Vec(0.5f, 0.5f);  // what is in the middle of the map
	enum { NOTHING, MAP, BAR } held = NOTHING;
	int last = -1;               // the one clicked last, for two clicks
	double lastAt = 0.0;
	int deck = -1;               // CONFLUENCE: the deck chosen, -1 = the first empty one
	int64_t to = -1;             // the machine of that choice
	std::string said;
	bool saidBad = false;
	double saidAt = -100.0;
	bool fresh = false;          // just opened: its text chosen

	Words* words;
	std::vector<KindBtn*> kinds;
	Btn *dest, *before, *after, *place, *folder, *shut, *alikeB, *any, *phones, *put_;
	widget::FramebufferWidget* sheet;
	Points* points;

	Finder() {
		voices.resize(foret::kAllVoices);
		for (int v : foret::kVoiceOrder) {
			auto& s = voices[v];
			const int sf = foret::voiceSoundFamily(v);
			s.name = foret::voiceShort(v);
			s.folder = foret::familyName(sf);
			s.kind = kindOfDrum(sf);
			s.hay = foret::sampleLower(s.name + " " + foret::kSoundFamilyLong[sf] + " " + appeng::soundKindName(s.kind));
		}
		for (int g = -1; g < 3; ++g) {
			auto* b = kit::button(this, 0, 0, 74, 24, g < 0 ? "ALL" : groups[g], [this, g] {
				source = g, like.clear(), sift(), roll = 0.f;
			});
			b->lit = [this, g] { return source == g && like.empty(); };
			sources.push_back(b);
		}
		dest = kit::button(this, 0, 0, 10, 28, "", [this] { machines(); });
		dest->dynamic = [] { Item* i = H().find(current()); return (i && takes(*i) ? i->name : std::string("Choose a machine")) + "  ▾"; };
		dest->bold = true;
		before = kit::button(this, 0, 0, 28, 28, "<", [this] { placeBy(-1); });
		after = kit::button(this, 0, 0, 28, 28, ">", [this] { placeBy(1); });
		before->tip = "The place before", after->tip = "The next place";
		place = kit::button(this, 0, 0, 10, 28, "", [this] { placeBy(1); });
		place->dynamic = [this] { return where(); };
		place->flat = true;
		folder = kit::button(this, 0, 0, 90, 28, "FOLDERS  ▾", [this] { folders(); });
		shut = kit::button(this, 0, 0, 62, 28, "CLOSE", [] { finder(false); });
		words = kit::put(this, new Words, 0, 0, 230, 30);
		words->placeholder = "A word: kick, rim, acid, a folder…";
		words->key = [this](int k, int mods, bool again) { return key(k, mods, again); };
		words->changed = [this] { like.clear(), sift(), roll = 0.f; };
		for (int k = -1; k < appeng::kSoundKinds; k++) {
			auto* b = kit::put(this, new KindBtn, 0, 0, 10, 30);
			b->label = k < 0 ? "ALL" : appeng::soundKindName(k);
			b->size = 13.f;
			b->tint = hex(k < 0 ? kText : kTint[k]);
			b->lit = [this, k] { return kind == k; };
			b->action = [this, k] { kind = k, like.clear(), sift(), roll = 0.f; };
			kinds.push_back(b);
		}
		alikeB = kit::button(this, 0, 0, 116, 30, "LIKE THIS ONE", [this] { alike(); });
		alikeB->tip = "The sounds nearest to the one chosen";
		alikeB->enabled = [this] { return !like.empty() || (sel >= 0 && sound(sel).heard); };
		alikeB->lit = [this] { return !like.empty(); };
		any = kit::button(this, 0, 0, 104, 30, "SURPRISE ME", [this] { surprise(); });
		any->tip = "One at random, of the kind and the words chosen";
		any->enabled = [this] { return !found.empty(); };
		phones = kit::button(this, 0, 0, 96, 30, "HEADPHONES", [] { Audition::get().cue = !Audition::get().cue; });
		phones->tip = "Listen in the headphones of the card alone";
		phones->lit = [] { return Audition::get().cue.load(); };
		put_ = kit::button(this, 0, 0, 104, 30, "PUT IT THERE", [this] { give(); });
		put_->tip = "Enter, or two clicks on a sound";
		put_->bold = true, put_->lit = [this] { return ready() && rowOfSel() >= 0; };
		sheet = new widget::FramebufferWidget, addChild(sheet);
		points = new Points, points->of = this, sheet->addChild(points);
	}

	// ----------------------------------------------------------------- where it is on the screen
	Rect card() const {
		const Vec s(std::min(940.f, box.size.x - 32.f), std::min(580.f, box.size.y - 78.f));
		return Rect(Vec(std::round((box.size.x - s.x) / 2), std::round(std::max(58.f, (box.size.y - s.y) / 2))), s);
	}
	Rect listR() const { const Rect c = card(); return Rect(c.pos.plus(Vec(12, 114)), Vec(kListW, c.size.y - 114 - 56)); }
	Rect mapR() const { const Rect c = card(); return Rect(c.pos.plus(Vec(24 + kListW, 114)), Vec(c.size.x - kListW - 36, c.size.y - 114 - 56)); }
	int rows() const { return std::max(1, int(listR().size.y / kRow)); }
	float rollMost() const { return std::max(0.f, float(int(found.size()) - rows())); }
	Rect rowR(int k) const { const Rect l = listR(); return Rect(l.pos.plus(Vec(0, (k - roll) * kRow)), Vec(l.size.x - 10, kRow - 2)); }
	int rowAt(Vec p) const {
		const Rect l = listR();
		if (!l.contains(p) || p.x > l.getRight() - 10) return -1;
		const int k = int(std::floor((p.y - l.pos.y) / kRow + roll));
		return k >= 0 && k < int(found.size()) && found[k] >= 0 ? k : -1;
	}
	Vec scale() const { return Vec(std::max(10.f, mapR().size.x - 30) * zoom, std::max(10.f, mapR().size.y - 30) * zoom); }
	Vec onMap(const FoundSound& s) const { return Vec((s.x - look.x) * scale().x, (s.y - look.y) * scale().y).plus(mapR().size.mult(0.5f)); }  // from its corner
	float dotR() const {
		const float d = 0.76f / std::sqrt(std::max(1.f, float(book->s.size())));
		return math::clamp(0.4f * d * std::min(scale().x, scale().y), 1.4f, 7.f);
	}
	int pointAt(Vec p) const {
		if (!mapR().contains(p)) return -1;
		const Vec q = p.minus(mapR().pos);
		float best = std::max(8.f, dotR() + 3.f);
		best *= best;
		int got = -1;
		for (const int i : found) {
			if (i < 0 || i >= files() || !book->s[i].heard) continue;
			const Vec d = onMap(book->s[i]).minus(q);
			if (const float r = d.x * d.x + d.y * d.y; r < best) best = r, got = i;
		}
		return got;
	}
	void keepLook() { look = Vec(math::clamp(look.x, 0.f, 1.f), math::clamp(look.y, 0.f, 1.f)), sheet->setDirty(); }

	// ----------------------------------------------------------------- the sounds
	void sift() {
		found.clear();
		in.assign(book->s.size(), 0);
		const int n = int(book->s.size());
		if (!like.empty()) {
			for (int i = 0; i < n; i++)
				if (book->s[i].path == like) found = SoundMap::alike(*book, i, 60);
			if (drums && !found.empty()) found.insert(found.begin(), -4);
		}
		else {
			std::vector<std::string> w;
			for (const std::string& t : string::split(foret::sampleLower(words->text), " "))
				if (!t.empty()) w.push_back(t);
			if (drums) for (int g = 0; g < 2; ++g) {
				if (source >= 0 && source != g) continue;
				bool first = true;
				for (int v : foret::kVoiceOrder) {
					if (int(foret::voiceNature(v)) != g) continue;
					const auto& s = voices[v];
					if (kind >= 0 && s.kind != kind) continue;
					if (std::any_of(w.begin(), w.end(), [&](const std::string& t) { return s.hay.find(t) == std::string::npos; })) continue;
					if (first) found.push_back(-2 - g), first = false;
					found.push_back(n + v);
				}
			}
			const size_t start = found.size();
			std::vector<int> later;  // the words are in its folder, not in its name
			for (int i = 0; (source < 0 || source == 2) && i < n; i++) {
				const FoundSound& s = book->s[i];
				if (kind >= 0 && s.kind != kind) continue;
				bool all = true, name = true;
				for (const std::string& t : w) {
					const size_t at = s.hay.find(t);
					all = all && at != std::string::npos, name = name && at < s.name.size();
				}
				if (all) (name ? found : later).push_back(i);
			}
			found.insert(found.end(), later.begin(), later.end());
			if (drums && found.size() > start) found.insert(found.begin() + start, -4);
		}
		for (const int i : found) if (i >= 0 && i < n) in[i] = 1;
		roll = math::clamp(roll, 0.f, rollMost());
		row = point = last = -1;
		sheet->setDirty();
	}
	void take(std::shared_ptr<const SoundBook> b) {
		const int voice = sel >= files() ? sel - files() : -1;
		book = std::move(b), sel = voice < 0 ? -1 : files() + voice;
		for (int i = 0; i < int(book->s.size()); i++)
			if (book->s[i].path == path) sel = i;
		sift();
	}
	int rowOfSel() const {
		const auto i = std::find(found.begin(), found.end(), sel);
		return sel < 0 || i == found.end() ? -1 : int(i - found.begin());
	}
	void reveal() {
		if (const int k = rowOfSel(); k >= 0) roll = math::clamp(roll, float(std::max(0, k - rows() + 1)), float(k));
		if (sel < 0 || !sound(sel).heard) return;
		const Vec p = onMap(sound(sel));
		if (!Rect(Vec(), mapR().size).contains(p)) look = Vec(sound(sel).x, sound(sel).y), keepLook();
	}
	void hear(int i) {
		if (i < 0) return;
		if (i >= files()) {
			sel = i, path.clear(), said.clear();
			Audition::get().stop();
			return;
		}
		sel = i, path = book->s[i].path, said.clear();
		Audition::get().play(path);
	}
	void by(int n) {
		if (found.empty()) return;
		const int k = rowOfSel();
		int j = k < 0 ? 0 : math::clamp(k + n, 0, int(found.size()) - 1);
		if (found[j] < 0) j += j && n < 0 ? -1 : 1;
		hear(found[j]), reveal();
	}
	void surprise() {
		if (found.empty()) return;
		int i;
		do { i = found[random::u32() % found.size()]; } while (i < 0);
		hear(i), reveal();
	}
	void alike() {
		if (!like.empty()) return like.clear(), sift(), reveal();
		if (sel < 0 || !sound(sel).heard) return;
		like = path, roll = 0.f, sift(), reveal();
	}

	// ----------------------------------------------------------------- where it goes
	int deckNow() const { return to == current() && deck >= 0 ? deck : decksFree(); }
	bool ready() const {
		Item* i = H().find(current());
		return i && takes(*i);
	}
	std::string where() const {
		Item* i = H().find(current());
		if (!i || !takes(*i)) return i && !i->core ? i->name + " plays no sound file" : "";
		if (isDecks(*i)) return deckNow() < 0 ? "every deck is loaded: choose one" : string::f("deck %c", 'A' + deckNow());
		return machine(i->id)->soundPlace();
	}
	void placeBy(int n) {
		Item* i = H().find(current());
		if (!i || !takes(*i)) return machines();
		if (isDecks(*i)) deck = math::eucMod(std::max(deckNow(), n > 0 && deckNow() < 0 ? -1 : 0) + n, kDeckCount), to = i->id;
		else machine(i->id)->soundPlaceBy(n);
	}
	void machines() {
		ui::Menu* m = createMenu();
		m->addChild(createMenuLabel("The sound goes to"));
		int n = 0;
		for (const Item& i : H().items)
			if (takes(i)) {
				const int64_t id = i.id;
				m->addChild(createMenuItem(i.name, CHECKMARK(id == current()), [id] { select(id); })), n++;
			}
		if (!n) m->addChild(createMenuLabel("No machine here plays a sound file: add FORÊT, GRAINE, RÉCOLTE, ÉPINE…"));
	}
	void tell(const std::string& s, bool bad) { said = s, saidBad = bad, saidAt = system::getTime(), H().notice(s, bad); }
	void give() {
		Item* i = H().find(current());
		if (rowOfSel() < 0) return by(0);  // none chosen in what is shown: the first one, heard
		if (!i || !takes(*i)) return tell(i && !i->core ? i->name + " plays no sound file: choose where it goes, at the top" : "Choose a machine at the top", true);
		if (sel >= files()) {
			const bool ok = finderPutVoice(i->id, sel - files());
			return tell(ok ? sound(sel).name + " > " + where() : "Select a FORET track", !ok);
		}
		const FoundSound s = sound(sel);
		const std::string at = where(), name = i->name;
		std::string why;
		bool ok = true;
		if (isDecks(*i)) {
			const int d = deckNow();
			if (d < 0) return tell("Every deck is loaded: choose one with < and >", true);
			decksPut(s.path, d), deck = -1;
		}
		else ok = machine(i->id)->takeSound(s.path, why);
		if (ok) tell(string::f("%s > %s%s%s%s%s", s.name.c_str(), name.c_str(), at.empty() ? "" : ", ", at.c_str(), why.empty() ? "" : ": ", why.c_str()), false);
		else tell(name + ": " + (why.empty() ? std::string("it could not take this file") : why), true);
	}

	// ----------------------------------------------------------------- the folders
	void folders() {
		ui::Menu* m = createMenu();
		m->addChild(createMenuItem("Add a folder of sounds…", "", [] {
			char* p = osdialog_file(OSDIALOG_OPEN_DIR, nullptr, nullptr, nullptr);
			if (!p) return;
			SoundMap::get().addFolder(p);
			std::free(p);
		}));
		m->addChild(createMenuItem("Read the folders again", "", [] { readFolders(); }));
		m->addChild(createMenuItem("Open Documents/PushRack/Samples", "", [] { system::createDirectories(mine()), system::openDirectory(mine()); }));
		const std::vector<std::string> own = SoundMap::get().folders();
		if (own.empty()) return;
		m->addChild(new ui::MenuSeparator);
		m->addChild(createMenuLabel("Your folders"));
		for (const std::string& f : own)
			m->addChild(createSubmenuItem(f, "", [f](ui::Menu* s) {
				s->addChild(createMenuItem("Open it", "", [f] { system::openDirectory(f); }));
				s->addChild(createMenuItem("Take it off this list", "the files stay", [f] { SoundMap::get().dropFolder(f); }));
			}));
	}

	// ----------------------------------------------------------------- the hands
	bool key(int k, int mods, bool again) {
		if (mods) return false;
		switch (k) {
			case GLFW_KEY_ESCAPE: return again || (finder(false), true);
			case GLFW_KEY_ENTER: case GLFW_KEY_KP_ENTER: return again || (give(), true);
			case GLFW_KEY_DOWN: return by(1), true;
			case GLFW_KEY_UP: return by(-1), true;
			case GLFW_KEY_PAGE_DOWN: return by(rows()), true;
			case GLFW_KEY_PAGE_UP: return by(-rows()), true;
			case GLFW_KEY_SPACE:  // no word begins by it
				if (!words->text.empty()) return false;
				if (auto& t = core::Registry::get().transport; !again) t.askRun(!t.running.load());
				return true;
			case GLFW_KEY_RIGHT: return words->text.empty() && (by(1), true);
			case GLFW_KEY_LEFT: return words->text.empty() && (by(-1), true);
			default: return false;
		}
	}
	void onHover(const HoverEvent& e) override {
		row = rowAt(e.pos), point = pointAt(e.pos);
		OpaqueWidget::onHover(e);
	}
	void onLeave(const LeaveEvent& e) override { row = point = -1; }
	void rollTo(float y) {
		const Rect l = listR();
		roll = math::clamp((y - l.pos.y) / l.size.y * found.size() - 0.5f * rows(), 0.f, rollMost());
	}
	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (!kit::mine(this, e) || e.action != GLFW_PRESS || e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (!card().contains(e.pos)) return finder(false);
		held = NOTHING;
		const Rect l = listR();
		if (l.contains(e.pos) && e.pos.x > l.getRight() - 10) return held = BAR, rollTo(grab = e.pos.y);
		const int k = rowAt(e.pos), i = k >= 0 ? found[k] : pointAt(e.pos);
		const double now = system::getTime();
		const bool twice = i == last && now - lastAt < 0.4;
		last = i, lastAt = twice ? 0.0 : now;
		if (mapR().contains(e.pos)) held = MAP;
		if (i >= 0) {
			if (twice) return give();
			hear(i);
			if (k < 0) reveal();
		}
		else if (twice && held == MAP) zoom = 1.f, look = Vec(0.5f, 0.5f), keepLook();
	}
	void onDragMove(const DragMoveEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT) return;
		if (held == BAR) rollTo(grab += e.mouseDelta.y);
		if (held == MAP) look = look.minus(Vec(e.mouseDelta.x / scale().x, e.mouseDelta.y / scale().y)), keepLook();
	}
	void onPathDrop(const PathDropEvent& e) override {
		int n = 0;
		for (const std::string& p : e.paths)
			if (system::isDirectory(p)) SoundMap::get().addFolder(p), n++;
		tell(n ? "Your folder is read" : "Drop a folder here: its sounds come in the list", !n);
		e.consume(this);
	}
	void onDragEnd(const DragEndEvent& e) override { held = NOTHING; }
	void onHoverScroll(const HoverScrollEvent& e) override {
		e.consume(this);
		if (listR().contains(e.pos)) roll = math::clamp(roll - e.scrollDelta.y / 50.f * 3.f, 0.f, rollMost());
		if (!mapR().contains(e.pos)) return;
		const Vec q = e.pos.minus(mapR().getCenter());
		const Vec under = look.plus(Vec(q.x / scale().x, q.y / scale().y));  // it stays under the mouse
		zoom = math::clamp(zoom * std::exp2(e.scrollDelta.y / 50.f * 0.35f), 1.f, 40.f);
		look = zoom <= 1.f ? Vec(0.5f, 0.5f) : under.minus(Vec(q.x / scale().x, q.y / scale().y));
		keepLook();
	}
	bool spot(const char* word, Rect& out) override {
		if (same(word, "#map")) return place_(mapR(), out);
		const bool map = std::strncmp(word, "map ", 4) == 0;  // "map kick_01": its point
		for (int k = 0; k < int(found.size()); k++) {
			if (found[k] < 0) continue;
			const FoundSound& s = sound(found[k]);
			if (!same(map ? word + 4 : word, s.name.c_str())) continue;
			if (map) return s.heard && place_(Rect(mapR().pos.plus(onMap(s)).minus(Vec(2, 2)), Vec(4, 4)), out);
			if (k >= roll && k < roll + rows()) return place_(rowR(k), out);
		}
		return false;
	}
	bool place_(Rect r, Rect& out) { return appcore::Spots::place(this, r, out); }

	// ----------------------------------------------------------------- each frame
	void opened() {
		readFolders();
		fresh = true, row = point = -1, held = NOTHING, said.clear();
	}
	void step() override {
		if (!visible) return;
		if (auto b = SoundMap::get().book(); b != book) take(b);
		const Rect c = card();
		auto at = [&](widget::Widget* w, float x, float y, float width) { w->box.pos = c.pos.plus(Vec(x, y)), w->box.size.x = width; };
		const float r = c.size.x;
		at(shut, r - 74, 11, 62), at(folder, r - 74 - 100, 11, 94);
		at(dest, 128, 11, 170);
		Item* i = H().find(current());
		Instrument* m = i ? machine(i->id) : nullptr;
		const bool isDrum = i && i->m && i->m->model && i->m->model->slug == "Foret";
		if (drums != isDrum) {
			drums = isDrum, source = -1, roll = 0.f;
			if (sel >= files()) sel = -1;
			sift();
		}
		for (size_t g = 0; g < sources.size(); ++g) {
			sources[g]->visible = drums;
			at(sources[g], 12 + g * 79, 86, 75);
		}
		const bool more = i && takes(*i) && (isDecks(*i) || m->soundPlaces() > 1);
		before->visible = after->visible = more;
		at(before, 304, 11, 28), at(after, 335, 11, 28);
		at(place, more ? 366 : 304, 11, std::max(40.f, r - 182 - (more ? 366 : 304)));
		place->left = true;
		at(words, 12, 48, 226);
		const float w = (r - 12 - 246) / kinds.size();
		for (size_t k = 0; k < kinds.size(); k++) at(kinds[k], 246 + k * w, 48, w - 4);
		const float y = c.size.y - 42;
		at(put_, r - 116, y, 104), at(any, r - 226, y, 104), at(alikeB, r - 348, y, 116);
		phones->visible = H().audio && H().audio->cueOut >= 0;
		at(phones, r - 450, y, 96);
		const Rect map = mapR();
		if (!sheet->box.size.equals(map.size)) sheet->box.size = points->box.size = map.size, sheet->setDirty();
		sheet->box.pos = map.pos;
		bool menu = false;
		for (Widget* o : APP->scene->children) menu = menu || (dynamic_cast<ui::MenuOverlay*>(o) && !o->requestedDelete);
		if (!menu && APP->event->getSelectedWidget() != words) APP->event->setSelectedWidget(words);
		if (fresh && !menu) words->selectAll(), fresh = false;
		OpaqueWidget::step();
	}

	// ----------------------------------------------------------------- the drawing
	void cloud(NVGcontext* vg) {
		const float r = dotR();
		const Vec size = mapR().size, sc = scale(), mid = size.mult(0.5f);
		auto lay = [&](bool lit, int k, NVGcolor c) {
			bool any = false;
			nvgBeginPath(vg);
			for (size_t i = 0; i < book->s.size(); i++) {
				const FoundSound& s = book->s[i];
				if (!s.heard || bool(in[i]) != lit || (lit && s.kind != k)) continue;
				const Vec p((s.x - look.x) * sc.x + mid.x, (s.y - look.y) * sc.y + mid.y);
				if (p.x < -r || p.y < -r || p.x > size.x + r || p.y > size.y + r) continue;
				if (r < 3.f) nvgRect(vg, p.x - r, p.y - r, 2 * r, 2 * r);
				else nvgCircle(vg, p.x, p.y, r);
				any = true;
			}
			if (any) nvgFillColor(vg, c), nvgFill(vg);
		};
		lay(false, 0, hex(kLine, 0.8f));
		for (int k = 0; k < appeng::kSoundKinds; k++) lay(true, k, hex(kTint[k]));
	}
	void draw(const DrawArgs& a) override {
		const Rect c = card(), l = listR(), map = mapR();
		kit::box(a.vg, box.zeroPos(), hex(kGround, 0.35f), 0.f);
		kit::box(a.vg, c, hex(kPanel), 8.f);
		frame(a.vg, c, hex(kLine), 8.f);
		text(a.vg, c.pos.x + 14, c.pos.y + 25, "FIND A SOUND", 16.f, hex(kText), NVG_ALIGN_LEFT, true);

		// over the list: how many; over the map: how far the reading is
		SoundMap& sm = SoundMap::get();
		const int n = int(found.size()), all = sm.listed, done = sm.done;
		std::string many = like.empty() ? string::f(n == 1 ? "%d sound" : "%d sounds", n) : "Like " + system::getStem(like);
		if (!drums) text(a.vg, l.pos.x + 2, l.pos.y - 14, many, 13.f, hex(kDim), NVG_ALIGN_LEFT, false, l.size.x);
		if (done < all) text(a.vg, map.getRight() - 2, map.pos.y - 14, string::f("listening to your files: %d of %d", done, all), 13.f, hex(kAccent), NVG_ALIGN_RIGHT);
		else text(a.vg, map.getRight() - 2, map.pos.y - 14, "neighbours sound alike.  Wheel = zoom, drag = move", 13.f, hex(kFaint), NVG_ALIGN_RIGHT, false, map.size.x - 4);

		kit::box(a.vg, l, hex(kGround), 5.f);
		kit::box(a.vg, map, hex(kGround), 5.f);
		if (book->s.empty() && !drums) {
			const Vec m(c.getCenter().x, l.getCenter().y);
			if (sm.listing) text(a.vg, m.x, m.y, "Reading the folders…", 16.f, hex(kDim), NVG_ALIGN_CENTER);
			else {
				text(a.vg, m.x, m.y - 14, "No sound file yet.", 16.f, hex(kText), NVG_ALIGN_CENTER, true);
				text(a.vg, m.x, m.y + 10, "Put WAV or AIFF files in Documents/PushRack/Samples, or add a folder with FOLDERS, at the top.", 14.f, hex(kDim), NVG_ALIGN_CENTER, false, c.size.x - 40);
			}
		}
		else if (!n) text(a.vg, l.getCenter().x, l.pos.y + 40, "Nothing by that name", 14.f, hex(kDim), NVG_ALIGN_CENTER);

		nvgSave(a.vg);
		nvgIntersectScissor(a.vg, l.pos.x, l.pos.y, l.size.x, l.size.y);
		for (int k = std::max(0, int(roll)); k < n && k < roll + rows() + 1; k++) {
			const Rect r = rowR(k);
			if (found[k] < 0) {
				text(a.vg, r.pos.x + 8, r.getCenter().y, groups[-2 - found[k]], 13.f, hex(kAccent), NVG_ALIGN_LEFT, true);
				continue;
			}
			const FoundSound& s = sound(found[k]);
			const bool on = found[k] == sel;
			if (on || k == row) kit::box(a.vg, r, hex(on ? kAccent : kHover), 4.f);
			if (const float at = on && found[k] < files() ? Audition::get().at() : -1.f; at >= 0.f) kit::box(a.vg, Rect(Vec(r.pos.x, r.getBottom() - 2), Vec(r.size.x * at, 2)), hex(kText), 0.f);
			dot(a.vg, Vec(r.pos.x + 11, r.getCenter().y), 4.f, hex(on ? kGround : kTint[s.kind]));
			const std::string t = found[k] >= files() ? s.folder : s.heard ? string::f(s.seconds < 10.f ? "%.2f s" : "%.0f s", s.seconds) : "";
			text(a.vg, r.pos.x + 22, r.getCenter().y + 0.5f, s.name, 14.f, hex(on ? kGround : kText), NVG_ALIGN_LEFT, on, r.size.x - 78);
			text(a.vg, r.getRight() - 6, r.getCenter().y + 0.5f, t, 13.f, hex(on ? kGround : kDim), NVG_ALIGN_RIGHT);
		}
		nvgRestore(a.vg);
		if (rollMost() > 0.f) {
			const float h = std::max(18.f, l.size.y * rows() / n);
			kit::box(a.vg, Rect(Vec(l.getRight() - 7, l.pos.y + (l.size.y - h) * roll / rollMost()), Vec(5, h)), hex(kLine), 2.f);
		}

		// the one chosen, or what was just done
		const float y = c.getBottom() - 27, room = (phones->visible ? phones : alikeB)->box.pos.x - c.pos.x - 26;
		if (!said.empty() && system::getTime() - saidAt < 6.0) text(a.vg, c.pos.x + 14, y, said, 14.f, hex(saidBad ? kRed : kGreen), NVG_ALIGN_LEFT, false, room);
		else if (rowOfSel() >= 0) {
			const FoundSound& s = sound(sel);
			std::string t = sel >= files() ? "Enter to load  " : "";
			if (drums) t += std::string(sel >= files() ? groups[int(foret::voiceNature(sel - files()))] : "SAMPLE") + "  ";
			t += appeng::soundKindName(s.kind);
			if (s.note >= 0) t += "  " + noteName(s.note);
			text(a.vg, c.pos.x + 14, y - 9, s.name, 15.f, hex(kText), NVG_ALIGN_LEFT, true, room);
			text(a.vg, c.pos.x + 14, y + 9, t + "  " + s.folder, 13.f, hex(kDim), NVG_ALIGN_LEFT, false, room);
		}
		else text(a.vg, c.pos.x + 14, y, drums ? "Select a voice or hear a file. Enter to load." : "Click = listen.  Two clicks or Enter = put it there.  Arrows = the next one.", 14.f, hex(kDim), NVG_ALIGN_LEFT, false, room);

		OpaqueWidget::draw(a);

		// over the points: the one chosen, the one under the mouse
		nvgSave(a.vg);
		nvgIntersectScissor(a.vg, map.pos.x, map.pos.y, map.size.x, map.size.y);
		auto ring = [&](int i, uint32_t c2) {
			nvgBeginPath(a.vg);
			const Vec p = map.pos.plus(onMap(book->s[i]));
			nvgCircle(a.vg, p.x, p.y, dotR() + 3.f);
			nvgStrokeWidth(a.vg, 2.f), nvgStrokeColor(a.vg, hex(c2)), nvgStroke(a.vg);
		};
		if (sel >= 0 && sound(sel).heard) ring(sel, kText);
		const int over = point >= 0 ? point : row >= 0 ? found[row] : -1;
		if (over >= 0 && sound(over).heard) {
			ring(over, kAccent);
			const std::string& s = sound(over).name;
			const float w = std::min(300.f, textW(a.vg, s, 14.f) + 16);
			const Vec p = map.pos.plus(onMap(sound(over)));
			const Rect r(Vec(math::clamp(p.x - w / 2, map.pos.x + 2, std::max(map.pos.x + 2, map.getRight() - w - 2)), p.y - 34 > map.pos.y ? p.y - 34 : p.y + 12), Vec(w, 22));
			kit::box(a.vg, r, hex(kRaised), 4.f);
			text(a.vg, r.getCenter().x, r.getCenter().y + 0.5f, s, 14.f, hex(kText), NVG_ALIGN_CENTER, false, w - 10);
		}
		nvgRestore(a.vg);
	}
};
Finder* finderW = nullptr;
bool finderOn = false;
}  // namespace

// Family rows for the page. Only static engine labels go here. File names
// are read on demand from the track's sample library, a page at a time.
std::string finderVoices(int family) {
	using namespace foret;
	int vs[kOrderCount];
	const int count = voicesOfSound(familyAt(family), vs);
	std::string out = string::f("[%d,[", kSampleVoice);
	bool first = true;
	for (int g = 0; g <= int(VoiceNature::Empty); ++g)
		for (int i = 0; i < count; ++i) {
			const int v = vs[i];
			if (int(voiceNature(v)) != g) continue;
			out += string::f(R"(%s[%d,"%s","%s",[)", first ? "" : ",", v, voiceShort(v), g < 3 ? groups[g] : "");
			first = false;
			if (v == kPercFirst + perc::BYTEBEAT) {
				out += R"([3,"0","1","2","3","4","5","6","7"],[4)";
				for (const char* s : spore::bytebeat::kFormulaNames) out += string::f(R"(,"%s")", s);
				out += R"(],[5,"OWN","AND","OR","XOR","ADD"],[6,"OFF","ON"],[7,"1/4","1/2","1","2","4"],[8,"1","2","3","4","5","6","7","8"])";
			}
			if (v == kPercFirst + perc::DFAM) {
				out += "[10";
				for (int j = 1; j <= 16; ++j) out += string::f(R"(,"%d")", j);
				out += "]";
			}
			bool start = true;
			for (int k = 0; k < foret::lib::kControls; ++k) {
				const bool world = worldVoice(v);
				const int b = world ? v - kWorldVoiceFirst : boxVoice(v) ? boxKindOfVoice(v) : -1;
				if (b < 0) break;
				const int n = world ? monde::stepsOf(b, k) : boites::stepsOf(b, k);
				if (!n) continue;
				out += string::f("%s[%d", start ? "" : ",", k + 1);
				start = false;
				for (int j = 0; j < n; ++j) {
					const float x = (j + 0.5f) / n;
					out += string::f(R"(,"%s")", world ? monde::stepWord(b, k, x) : boites::stepWord(b, k, x));
				}
				out += "]";
			}
			const auto p = foret::scale::pitchOfVoice(v);
			out += string::f("],%d]", p.pitched() ? 1 : p.law == foret::scale::LAW_KEYED ? 2 : 0);
		}
	return out + "]]";
}

widget::Widget* createFinder() { return finderW = new Finder; }
bool finderOpen() { return finderOn; }
widget::Widget* finderTop() { return finderOn ? finderW : nullptr; }
void finder(bool open) {
	if (!finderW) return;
	if (open == finderOn) return;
	finderOn = open;
	if (open) gallery(false), soundList(false), welcome(false), finderW->opened();
	else Audition::get().stop(), APP->event->setSelectedWidget(nullptr);
}
bool finderKey(const widget::Widget::HoverKeyEvent& e) {
	if (!finderOn || !finderW || e.action == GLFW_RELEASE) return false;
	const int mods = e.mods & RACK_MOD_MASK;
	if (e.action == GLFW_PRESS && e.isKeyCommand(GLFW_KEY_F, RACK_MOD_CTRL)) return finder(false), true;
	if ((e.action == GLFW_PRESS || e.action == GLFW_REPEAT) && finderW->key(e.key, mods, e.action == GLFW_REPEAT)) return true;
	return !(mods & RACK_MOD_CTRL) && !(e.key >= GLFW_KEY_F1 && e.key <= GLFW_KEY_F25);  // a letter never plays what is behind
}
void finderClose() {
	Audition::get().close();
	SoundMap::get().close();
}
void finderOnly(const std::string& folder) { onlyFolder = folder, readFolders(); }
bool finderReady() {
	SoundMap& m = SoundMap::get();
	return !m.listing && m.book()->whole;
}
std::string finderSays() {
	std::string t = Audition::get().said() + "\n";
	const auto b = SoundMap::get().book();
	for (const FoundSound& s : b->s) t += string::f("%s  %s  %.2f s  note %d  at %.3f %.3f\n", s.name.c_str(), appeng::soundKindName(s.kind), s.seconds, s.note, s.x, s.y);
	return t;
}
}  // namespace shell
