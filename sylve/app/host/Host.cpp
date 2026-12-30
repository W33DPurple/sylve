#include <ctime>
#include "Host.hpp"
#include "Control.hpp"
#include "Keys.hpp"
#include "StaticPlugin.hpp"
#include "Version.hpp"
#include "../engine/Arrangement.hpp"
#include "../engine/AudioTracks.hpp"
#include "../engine/Export.hpp"
#include "../../src/core/CernesGeom.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/JsonFile.hpp"
#include "../../src/core/Meter.hpp"
#include "../../src/core/Guests.hpp"
#include "../../src/core/KnobsMachines.hpp"
#include "../../src/push/PushLink.hpp"
#include "../../src/push/Push23.hpp"
#include "../../src/push/Screen.hpp"
#include <osdialog.h>
#include <patch.hpp>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

using namespace rack;

namespace host {

void installTap() {
	appeng::tapHook().of = [](Module* m) -> void* { return dynamic_cast<Instrument*>(m); };
	appeng::tapHook().read = [](void* p, int64_t frame, float& l, float& r) {
		core::AudioLink& a = static_cast<Instrument*>(p)->audioLink;
		return a.used() && a.read(frame, l, r, true);
	};
	static auto link = [](void* p, int bus) -> core::AudioLink& {
		Instrument* i = static_cast<Instrument*>(p);
		core::AudioLink* v[] = {&i->audioLink, &i->fxSendA, &i->fxSendB, &i->fxSendC, &i->fxSendD};
		return *v[bus + 1];
	};
	appeng::tapHook().send = [](void* p, int bus, int64_t frame, float& l, float& r) { return link(p, bus).read(frame, l, r, true); };
	appeng::tapHook().write = [](void* p, int bus, int64_t frame, float l, float r) {
		core::AudioLink& a = link(p, bus);
		if (bus >= 0 || a.used()) a.write(frame, l, r, bus < 0 && a.patched.load());
	};
}
Host& get() { static Host* h = new Host; return *h; }
std::string localAppData() {
#ifdef _WIN32
	const wchar_t* w = _wgetenv(L"LOCALAPPDATA");  // getenv speaks the code page of Windows: "Jérôme" is no path of Rack
	return w ? string::UTF16toUTF8(w) : "";
#else
	// Where VCV Rack 2 keeps its own folder too (asset.cpp)
	const char* home = std::getenv("HOME");
	const std::string h = home ? home : "";
#ifdef __APPLE__
	return h.empty() ? "" : h + "/Library/Application Support";
#else
	const char* data = std::getenv("XDG_DATA_HOME");
	return data && *data == '/' ? data : h.empty() ? "" : h + "/.local/share";
#endif
#endif
}

struct Known { const char* slug; const char* name; uint32_t color; const char* about; };
static const Known kKnown[] = {
	{"PushCore", "PUSH CORE", 0xEDE3CC, "The trunk: Push 1, XL 3, clock, mixer, effects, master"},
	{"Session", "SESSION", 0xEDE3CC, "The scenes of every machine"},
	{"Foret", "FORÊT", 0xE89A3C, "The drums: eight tracks, genres, samples"},
	{"Racine", "RACINE", 0xD0704A, "The bass"},
	{"Spore", "SPORE", 0xC6E04A, "The acid lead"},
	{"Chant", "CHANT", 0xE88AA8, "Melodies, played by the other machines"},
	{"Canopee", "CANOPÉE", 0x5CCFA6, "The big polysynth: pads, chords"},
	{"Pollen", "POLLEN", 0xE8C83A, "Granular CANOPÉE"},
	{"Source", "SOURCE", 0xF0806A, "Vocal CANOPÉE"},
	{"Rosee", "ROSÉE", 0x8CC8E8, "Resonators and drops"},
	{"Brume", "BRUME", 0xA8B0D0, "Drones and textures"},
	{"Friche", "FRICHE", 0xC8602E, "Dark drones, metal"},
	{"Liane", "LIANE", 0x9CC85A, "Polyrhythms that tie the machines together"},
	{"Epine", "ÉPINE", 0xE060B8, "One-shot sounds, psychedelic"},
	{"Graine", "GRAINE", 0x9ED85A, "The sampler"},
	{"Recolte", "RÉCOLTE", 0xE8C25A, "The loops"},
	{"Atelier", "ATELIER", 0xC890E8, "Wavetable sound design"},
	{"Lisiere", "LISIÈRE", 0xB4E070, "Four tracks of ATELIER sounds"},
	{"Confluence", "CONFLUENCE", 0x5AA8F0, "Four decks: your music files, mixed with the session"},
	{"Orage", "ORAGE", 0xB088F8, "Transitions, on the master"},
	{"Ecorce", "ÉCORCE", 0xC8885A, "Master processing"},
	{"Sentier", "SENTIER", 0xD8B482, "The song: scenes one after the other"},
	{"Seve", "SÈVE", 0xE89AD0, "Modulation for the whole rack"},
	{"Luciole", "LUCIOLE", 0xF0E070, "The image that follows the sound"},
	{"Turing", "TURING", 0xD8C8A0, "Guest: looping randomness, modulates its neighbour"},
	{"Chords", "CHORDS", 0xD8C8A0, "Guest: chords and progressions"},
	{"Keys", "KEYS", 0xD8C8A0, "Guest: a keyboard in the scale"},
	{"Steps", "STEPS", 0xD8C8A0, "Guest: an eight-row sequencer"},
	{"Chance", "CHANCE", 0xD8C8A0, "Guest: probabilities, through cables"},
	{"Grain", "GRAIN", 0xD8C8A0, "Guest: samples its neighbour, slices it"},
	{"Keybed", "KEYBED", 0xD8C8A0, "Guest: sampled instruments"},
	{"Knobs", "KNOBS", 0xD8C8A0, "Guest: eight settings of your choice"},
};
static const Known* known(const std::string& slug) {
	for (const Known& k : kKnown)
		if (slug == k.slug) return &k;
	return nullptr;
}
std::string label(plugin::Model* m) { const Known* k = known(m->slug); return k ? k->name : m->name; }
NVGcolor color(plugin::Model* m) {
	const Known* k = known(m->slug);
	const uint32_t c = k ? k->color : 0xA3967F;
	return nvgRGB(c >> 16, (c >> 8) & 255, c & 255);
}
const char* about(const std::string& slug) { const Known* k = known(slug); return k ? k->about : ""; }

bool isAux(const std::string& slug) { return guests::isGuest(slug.c_str()) || slug == "Knobs"; }
static bool hosts(const std::string& host, const std::string& guest) {
	if (isAux(host)) return false;
	return guest == "Knobs" ? knobsmap::ownMachine("PushRack", host.c_str()) : guests::isHost(host.c_str());
}
bool Host::takes(const Item& i, const std::string& slug) const { return hosts(i.m->model->slug, slug); }

Item* Host::find(int64_t id) {
	for (Item& i : items)
		if (i.id == id) return &i;
	return nullptr;
}

static int64_t seveMade = -1;  // the SÈVE no session asked for
void Host::refresh() {
	items.clear();
	seve = Item();
	core = nullptr;
	for (app::ModuleWidget* mw : APP->scene->rack->getModules()) {
		Item i;
		i.mw = mw, i.m = mw->module;
		if (!i.m) continue;
		i.id = i.m->id;
		i.name = label(i.m->model), i.color = color(i.m->model);
		i.core = appcore::isCore(i.m);
		if (auto* inst = dynamic_cast<Instrument*>(i.m)) i.sounds = inst->audioLink.used();
		items.push_back(i);
	}
	std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
		if (a.core != b.core) return a.core;
		if (a.mw->box.pos.y != b.mw->box.pos.y) return a.mw->box.pos.y < b.mw->box.pos.y;
		return a.mw->box.pos.x < b.mw->box.pos.x;
	});
	std::map<plugin::Model*, int> many;  // two of a kind say which: "CANOPÉE", "CANOPÉE 2", in the list, the mixer, LINKS, the song
	for (Item& i : items)
		if (i.nth = many[i.m->model]++; i.nth > 0) i.name += string::f(" %d", i.nth + 1);
	if (!order.empty()) {  // (the names were given by place: they do not change)
		auto at = [this](const Item& i) { return i.core ? ptrdiff_t(-1) : std::find(order.begin(), order.end(), i.id) - order.begin(); };
		std::stable_sort(items.begin(), items.end(), [&](const Item& a, const Item& b) { return at(a) < at(b); });
	}
	auto its = items.end();  // the session's own before the one made here
	for (auto it = items.begin(); it != items.end(); ++it)
		if (it->m->model->slug == "Seve" && (its == items.end() || its->id == seveMade)) its = it;
	if (its != items.end()) seve = *its, items.erase(its);
	for (Item& i : items)
		if (i.core) { core = &i; break; }
	for (Item& i : items) {
		const std::string& slug = i.m->model->slug;
		if (!(i.aux = isAux(slug))) continue;
		// the rule of core/Guests.hpp: the left-hand machine first (Knobs: the right-hand one)
		int64_t side[2] = {i.m->leftExpander.moduleId, i.m->rightExpander.moduleId};
		if (slug == "Knobs") std::swap(side[0], side[1]);
		for (int64_t s : side)
			if (Item* h = s >= 0 ? find(s) : nullptr)
				if (hosts(h->m->model->slug, slug)) { i.guestOf = h->name; break; }
	}
	if (core)
		for (Item& i : items)
			if (!i.core) i.ch = appcore::channelOf(core->m, i.m);
	static Module* told = nullptr;
	Module* now = core ? core->m : nullptr;
	if (audio && now != told) audio->setCore(now), told = now;
	static int64_t master = -1;
	if (core && core->id != master) {  // another session: a take of the master goes on with its PUSH CORE
		if (rec && master >= 0) rec->follow(master, core->id);
		master = core->id;
	}
	for (auto it = armed.begin(); it != armed.end();)
		it = find(*it) ? std::next(it) : armed.erase(it);
}

struct Carried : history::Action {
	std::vector<int64_t> was, now;
	void undo() override { get().order = was; }
	void redo() override { get().order = now; }
};
void Host::carry(int64_t id, int64_t before) {
	if (id == before || !find(id)) return;
	std::vector<int64_t> was, now;
	for (const Item& i : items) {
		if (i.core) continue;
		was.push_back(i.id);
		if (i.id == before) now.push_back(id);
		if (i.id != id) now.push_back(i.id);
	}
	if (std::find(now.begin(), now.end(), id) == now.end()) now.push_back(id);
	if (now == was) return;
	auto* a = new Carried;
	a->name = "place of " + find(id)->name + " in the list", a->was = order, a->now = now;
	APP->history->push(a);
	order = now;
	refresh();
}
void orderSave(json_t* rootJ) {
	json_object_set_new(rootJ, "sylveVersion", json_string(SYLVE_VERSION));  // (engine/Arrangement.cpp)
	json_t* bands = json_object();
	for (const auto& b : get().bands)
		if (get().find(b.first)) json_object_set_new(bands, std::to_string(b.first).c_str(), json_string(b.second.c_str()));
	if (json_object_size(bands)) json_object_set(rootJ, "pageBands", bands);
	json_decref(bands);
	if (get().order.empty()) return;
	json_t* a = json_array();
	for (int64_t id : get().order) json_array_append_new(a, json_integer(id));
	json_object_set_new(rootJ, "listOrder", a);
}
void orderLoad(json_t* rootJ) {
	get().order.clear(), get().bands.clear();
	const char* id;
	json_t* band;
	json_object_foreach(json_object_get(rootJ, "pageBands"), id, band)
		if (json_is_string(band)) get().bands[std::atoll(id)] = json_string_value(band);
	size_t k;
	json_t* v;
	json_array_foreach(json_object_get(rootJ, "listOrder"), k, v)
		if (json_is_integer(v)) get().order.push_back(json_integer_value(v));
}

static bool untouched(Module* m) {
	for (engine::ParamQuantity* q : m->paramQuantities)
		if (q && std::fabs(q->getValue() - q->getDefaultValue()) > 1e-6f) return false;
	return true;
}
void Host::keepSeve() {
	if (items.empty() && !seve.m) return;  // no session yet
	app::RackWidget* rack = APP->scene->rack;
	if (seve.m) {
		if (seveMade < 0 || find(seveMade) == nullptr) return;
		// Undo brought back the one of the session: the one made meanwhile goes, when nothing was done with it.
		Item* extra = find(seveMade);
		if (!untouched(extra->m)) return void(seveMade = -1);
		app::ModuleWidget* mw = extra->mw;
		seveMade = -1;
		rack->removeModule(mw);
		delete mw;
		return refresh();
	}
	plugin::Model* model = plugin::getModel("PushRack", "Seve");
	if (!model) return;
	Module* m = model->createModule();
	APP->engine->addModule(m);
	app::ModuleWidget* mw = model->createModuleWidget(m);
	rack->addModule(mw);
	// Under all the machines: the last of the Push's row, in nobody's way. No
	// entry of history: the session stays as saved.
	rack->setModulePosNearest(mw, RACK_OFFSET.plus(Vec(0.f, 12.f * RACK_GRID_HEIGHT)));
	rack->updateModuleOldPositions();
	seveMade = m->id;
	refresh();
}

bool Host::sureToStop(int what, const char* again) {
	static int asked = -1;
	static double at = -100.0;
	const double now = system::getTime();
	if (!core::Registry::get().transport.running.load() && (!rec || rec->state() == appeng::Recorder::IDLE)) return true;
	if (asked == what && now - at < 3.0) return asked = -1, true;
	asked = what, at = now;
	notice(again, true);
	return false;
}
void Host::notice(std::string s, bool bad) {
	INFO("%s", s.c_str());
	noticeText = std::move(s), noticeBad = bad, noticeAt = system::getTime();
}

// ---------------------------------------------------------------- recording

std::string Host::recordings() const { return recOpt.folder.empty() ? asset::user("Recordings") : recOpt.folder; }

static bool begin(Host& h, const std::set<int64_t>& ids) {
	std::vector<appeng::Recorder::Source> src;
	std::map<std::string, int> seen;
	std::string mute;
	for (Item& i : h.items) {
		if (!ids.count(i.id)) continue;
		if (!i.sounds && !i.core) { mute += (mute.empty() ? "" : ", ") + i.name; continue; }  // notes, scenes or inserts: its outputs are not its sound
		std::string n = i.core ? "MASTER" : i.name;
		const int k = ++seen[n];
		if (k > 1) n += " " + std::to_string(k);
		src.push_back({i.id, n});
	}
	if (src.empty()) return h.notice(mute.empty() ? "Nothing to record: no machine chosen" : mute + " has no sound of its own: record the machine it plays, or the master", true), false;
	appeng::Recorder::Options o = h.recOpt;
	o.folder = h.recordings();
	if (!h.rec->start(src, o)) return h.notice(h.rec->error().empty() ? "A recording is already running" : h.rec->error(), true), false;
	h.notice(string::f("Recording: %d file%s", int(src.size()), src.size() > 1 ? "s" : ""));
	return true;
}
bool Host::record() {
	std::set<int64_t> ids = armed;
	if (ids.empty() && core) ids.insert(core->id);
	return begin(*this, ids);
}
bool Host::recordOnly(int64_t id) { return begin(*this, {id}); }

bool Host::rewindSave(int bars, double seconds) {
	if (rewind->bars() < 1) bars = 0;
	if (rewind->save(bars, seconds, recordings(), recOpt.float32, recOpt.gainDb)) return notice("Catching up…"), true;
	return notice(rewind->busy() ? "A catch-up is already being written" : rewind->minutes ? "Nothing to catch up on yet" : "Catch-up is off (RECORDING tab)", true), false;
}
void Host::freeze(int64_t id, int bars) {
	Item* i = find(id);
	appeng::Slot* s = i && i->sounds && !i->core ? appeng::slotOf(i->m) : nullptr;
	if (!s || !s->tap) return notice("This machine has no sound to freeze", true);
	if (s->frozen.load()) return;
	if (i->m->isBypassed()) return notice(i->name + " is switched off", true);
	const core::Transport& t = core::Registry::get().transport;
	const bool runs = t.running.load();
	auto f = std::make_unique<appeng::Frozen>();
	f->prepare(bars, !runs, double(core::meter::bars(bars)), t.bpm.load(), APP->engine->getSampleRate(), 8.0);
	s->frozen.store(f.get(), std::memory_order_release);
	frozen[id] = std::move(f);
	notice(i->name + (runs ? string::f(": freezing %d bar%s, from the next bar", bars, bars > 1 ? "s" : "") : std::string(": freezing 8 seconds, the clock is stopped")));
}
void Host::thaw(int64_t id) {
	auto f = frozen.find(id);
	if (f != frozen.end()) f->second->thawAsk = true;
}
const appeng::Frozen* Host::ice(int64_t id) const {
	auto f = frozen.find(id);
	return f == frozen.end() || f->second->doneAt > 0.0 ? nullptr : f->second.get();
}
static void leave(Host& h, int64_t id, bool away) {
	appeng::Slot* s = nullptr;
	if (Item* i = h.find(id)) s = appeng::slotOf(i->m);
	h.leaving[id] = away;
	if (!s || !s->tap) return;
	if (auto f = h.frozen.find(id); f != h.frozen.end() && f->second->doneAt <= 0.0) f->second->leave = true;
	else if (!s->frozen.load()) {
		auto n = std::make_unique<appeng::Frozen>();
		n->leave = true;
		s->frozen.store(n.get(), std::memory_order_release);
		h.frozen[id] = std::move(n);
	}
}
void Host::remove(int64_t id) { if (Item* i = find(id); i && !i->core) leave(*this, id, true), leftAt = system::getTime(); }
void Host::toggle(int64_t id) {
	Item* i = find(id);
	if (!i) return;
	if (i->m->isBypassed() || i->core) {
		appeng::Slot* s = i->m->isBypassed() ? appeng::slotOf(i->m) : nullptr;
		if (appeng::Frozen* on = s && s->tap ? s->frozen.load() : nullptr) on->come();
		else if (s && s->tap) {
			auto n = std::make_unique<appeng::Frozen>();
			n->come();
			s->frozen.store(n.get(), std::memory_order_release);
			frozen[id] = std::move(n);
		}
		return i->mw->bypassAction(!i->m->isBypassed());
	}
	leave(*this, id, false), leftAt = system::getTime();
}
/// A set kept without thinking of it. A REC by hand is left alone; stopping it by hand holds until the next Play.
void Host::selfRecord(double now) {
	static bool was = false;
	const bool runs = core::Registry::get().transport.running.load();
	const bool idle = rec->state() == appeng::Recorder::IDLE;
	if (runs) playedAt = now;
	if (selfOn && idle) selfOn = false;
	if (selfOn && now - playedAt > 10.0) selfOn = false, rec->stop();
	else if (recSelf && runs && !was && idle && core) {
		const auto o = recOpt;
		recOpt.bars = 0, recOpt.onBar = false;
		selfOn = begin(*this, {core->id});
		recOpt = o;
	}
	was = runs;
}
static std::string asideOf(int64_t id) { return system::join(asset::user("removed"), std::to_string(id)); }
/// The sounds a machine holds (its loops, its takes) are written when it is saved only: before it goes, they are, and
/// kept out of the session's folder, which forgets the machines gone.
static void setAside(Module* m) {
	try {
		APP->engine->prepareSaveModule(m);
		const std::string from = m->getPatchStorageDirectory(), to = asideOf(m->id);
		system::removeRecursively(to);
		if (!system::isDirectory(from)) return;
		system::createDirectories(to);
		system::copy(from, to);
	}
	catch (std::exception& e) {
		WARN("Sounds of a machine taken away: %s", e.what());
	}
}
static void bringBack(int64_t id) {
	const std::string from = asideOf(id), to = system::join(APP->patch->autosavePath, "modules", std::to_string(id));
	if (!system::isDirectory(from)) return;
	try {
		system::removeRecursively(to);
		system::createDirectories(to);
		system::copy(from, to);
	}
	catch (std::exception& e) {
		WARN("Sounds of a machine brought back: %s", e.what());
	}
}
struct SoundsBack : history::ModuleAction {  // last in the action that takes a machine away: undone first
	void undo() override { bringBack(moduleId); }
	void redo() override {}
};
struct Added : history::ModuleAdd {  // a machine added: taken back, then given again, it is as it was when it went
	void undo() override {
		app::ModuleWidget* mw = APP->scene->rack->getModule(moduleId);
		if (!mw) return;
		setAside(mw->getModule());
		json_decref(moduleJ), moduleJ = nullptr;
		setModule(mw);
		history::ModuleAdd::undo();
	}
	void redo() override {
		bringBack(moduleId);
		history::ModuleAdd::redo();
	}
};
void Host::keep() {
	const double now = system::getTime();
	if (soundAt > 0.0 && now > soundAt) {
		soundAt = 0.0;
		if (audio) audio->quiet(false);
	}
	for (auto it = leaving.begin(); it != leaving.end();) {
		Item* i = find(it->first);
		const auto f = frozen.find(it->first);
		const bool silent = f == frozen.end() || f->second->state.load(std::memory_order_acquire) == appeng::Frozen::GONE || now - leftAt > 0.4;
		if (i && !silent) { ++it; continue; }
		const bool away = it->second;
		it = leaving.erase(it);
		if (!i) continue;
		const std::string n = i->name;
		if (away) {
			auto* back = new SoundsBack;
			back->moduleId = i->id;
			setAside(i->m);
			i->mw->removeAction();
			if (auto* h = dynamic_cast<history::ComplexAction*>(APP->history->actions.back())) h->push(back), h->name = "remove " + n;
			else delete back;
			notice(n + " removed (Ctrl+Z brings it back)"), refresh();
		}
		else i->mw->bypassAction(true), notice(n + " switched off: it no longer computes");
	}
	for (auto it = frozen.begin(); it != frozen.end();) {
		appeng::Frozen& f = *it->second;
		Item* i = find(it->first);
		appeng::Slot* s = i ? appeng::slotOf(i->m) : nullptr;
		if (f.doneAt > 0.0 ? now - f.doneAt > 1.0 : !s || s->frozen.load() != &f) {  // no turn of the machine still holds it
			it = frozen.erase(it);
			continue;
		}
		const int st = f.state.load(std::memory_order_acquire);
		if (f.doneAt <= 0.0 && i->m->isBypassed()) f.thawAsk = true;
		if (f.doneAt <= 0.0 && (st == appeng::Frozen::DONE || st == appeng::Frozen::FAILED || i->m->isBypassed())) {
			s->frozen.store(nullptr, std::memory_order_release);
			f.doneAt = now;
			if (!f.leave && !f.back) notice(i->name + (st == appeng::Frozen::FAILED ? ": freeze dropped, the clock stopped or jumped" : " plays for real again"), st == appeng::Frozen::FAILED);
		}
		++it;
	}
	if (rec && !appeng::Export::get().on()) selfRecord(now);
	if (!rewind) return;
	std::vector<appeng::Rewind::Source> v;
	if (core) v.push_back({core->id, "MASTER"});
	if (rewindAll) for (Item& i : items) if (i.sounds && !i.core) v.push_back({i.id, i.name});
	rewind->watch(v, APP->engine->getSampleRate());
	const auto files = rewind->done();
	if (files.empty()) return;
	if (files[0].empty()) return notice("The catch-up could not be written", true);
	caught = files;
	notice("Caught: " + system::getFilename(files[0]) + (files.size() > 1 ? string::f(" and %d more", int(files.size()) - 1) : ""));
}

// ----------------------------------------------------------------- machines

Module* Host::add(const std::string& slug) {
	if (slug == "PushCore" && core) return notice("There is already a PUSH CORE", true), nullptr;
	if (slug == "Seve" && seve.m) return notice("SÈVE is already here: the SÈVE button at the top, or the S key"), nullptr;
	plugin::Model* model = plugin::getModel("PushRack", slug);
	if (!model) return nullptr;
	Module* m = model->createModule();
	APP->engine->addModule(m);
	app::ModuleWidget* mw = model->createModuleWidget(m);
	app::RackWidget* rack = APP->scene->rack;
	// After the last machine; a row holds about three of them.
	Vec pos = RACK_OFFSET;
	for (app::ModuleWidget* o : rack->getModules())
		if (o != seve.mw) pos.y = std::max(pos.y, o->box.pos.y);  // (SÈVE stays under them all)
	for (app::ModuleWidget* o : rack->getModules())
		if (o->box.pos.y == pos.y) pos.x = std::max(pos.x, o->box.pos.x + o->box.size.x);
	// CHANT has no sound, it plays the machine that touches it: it stays in the row, beside it.
	if (pos.x + (slug == "Chant" ? 0.f : mw->box.size.x) - RACK_OFFSET.x > 3400.f) pos = Vec(RACK_OFFSET.x, pos.y + RACK_GRID_HEIGHT);
	rack->updateModuleOldPositions();
	rack->addModule(mw);
	rack->setModulePosNearest(mw, pos);
	auto* h = new Added;
	h->name = "add " + label(model);
	h->setModule(mw);
	APP->history->push(h);
	return m;
}

Module* Host::addGuest(const std::string& slug, int64_t hostId) {
	refresh();
	Item* h = find(hostId);
	plugin::Model* model = plugin::getModel("PushRack", slug);
	if (!model) return nullptr;
	const std::string name = label(model);
	auto alone = [&](std::string why) {
		Module* m = add(slug);
		notice(name + " added alone: " + why);
		return m;
	};
	if (!h || !takes(*h, slug)) return alone("first choose a machine that takes guests");
	app::RackWidget* rack = APP->scene->rack;
	const Rect hb = h->mw->box;
	bool right = true, left = true;  // free
	for (Item& i : items) {
		if (!i.aux || i.mw->box.pos.y != hb.pos.y) continue;
		if (std::fabs(i.mw->box.pos.x - hb.getRight()) < 1.f) right = false;
		if (std::fabs(i.mw->box.getRight() - hb.pos.x) < 1.f) left = false;
	}
	if (!right && !left) return alone(h->name + " already has its two guests");
	const std::string hostName = h->name;
	Module* m = model->createModule();
	app::ModuleWidget* mw = model->createModuleWidget(m);
	APP->engine->addModule(m);
	// Room for it in the row, and one HP between it and the machine on its other
	// side, which would be its host too.
	const float from = right ? hb.getRight() : hb.pos.x, w = mw->box.size.x;
	auto* all = new history::ComplexAction;
	all->name = "add " + name + " to " + hostName;
	rack->updateModuleOldPositions();
	for (Item& i : items)
		if (i.mw->box.pos.y == hb.pos.y && i.mw->box.pos.x > from - 1.f) i.mw->box.pos.x += w + RACK_GRID_WIDTH;
	all->push(rack->getModuleDragAction());
	mw->box.pos = Vec(right ? from : from + RACK_GRID_WIDTH, hb.pos.y);
	rack->addModule(mw);
	rack->updateExpanders();
	auto* a = new Added;
	a->setModule(mw);
	all->push(a);
	APP->history->push(all);
	refresh();
	notice(name + " is now the guest of " + hostName + (slug == "Chance" ? " (its gates are wired with cables: menu of its name, the old panels, then F4)" : ""));
	return m;
}

bool Host::seat(int64_t id, int64_t hostId) {
	refresh();
	Item *g = find(id), *h = hostId < 0 ? nullptr : find(hostId);
	if (!g || g == h || (hostId >= 0 && (!h || !takes(*h, g->m->model->slug)))) return false;
	app::RackWidget* rack = APP->scene->rack;
	Rect& b = g->mw->box;
	rack->updateModuleOldPositions();
	auto* all = new history::ComplexAction;
	if (h) {
		const Rect hb = h->mw->box;
		bool right = true, left = true;  // free
		for (Item& i : items) {
			if (!i.aux || i.id == id || i.mw->box.pos.y != hb.pos.y) continue;
			if (std::fabs(i.mw->box.pos.x - hb.getRight()) < 1.f) right = false;
			if (std::fabs(i.mw->box.getRight() - hb.pos.x) < 1.f) left = false;
		}
		if (!right && !left) return delete all, notice(h->name + " already has its two guests", true), false;
		const float from = right ? hb.getRight() : hb.pos.x;
		for (Item& i : items)
			if (i.id != id && i.mw->box.pos.y == hb.pos.y && i.mw->box.pos.x > from - 1.f) i.mw->box.pos.x += b.size.x + RACK_GRID_WIDTH;
		b.pos = Vec(right ? from : from + RACK_GRID_WIDTH, hb.pos.y);
		all->name = g->name + " beside " + h->name;
	}
	else {
		float end = 0.f;
		for (Item& i : items) if (i.id != id && i.mw->box.pos.y == b.pos.y) end = std::max(end, i.mw->box.getRight());
		b.pos.x = end + 2.f * RACK_GRID_WIDTH;
		all->name = g->name + " alone";
	}
	all->push(rack->getModuleDragAction());
	APP->history->push(all);
	rack->updateExpanders();
	refresh();
	return true;
}

std::string Host::soundDir(const Item& i) const { return system::join(asset::user("Sounds"), i.m->model->slug); }
std::vector<std::string> Host::sounds(const Item& i) const {
	std::vector<std::string> v;
	for (const std::string& p : system::getEntries(soundDir(i)))
		if (system::getExtension(p) == ".vcvm") v.push_back(p);
	std::sort(v.begin(), v.end());
	return v;
}
static std::string safeName(std::string s) {
	for (char& c : s)
		if (std::strchr("\\/:*?\"<>|", c) || uint8_t(c) < 32) c = '-';
	return string::trim(s);
}
void Host::saveSound(Item& i, std::string name, bool over) {
	name = safeName(name);
	const std::string dir = soundDir(i);
	system::createDirectories(dir);
	const std::string first = name;
	for (int k = first.empty() ? 1 : 2; name.empty() || (!over && system::exists(system::join(dir, name + ".vcvm"))); k++)
		name = first.empty() ? string::f("Sound %02d", k) : first + string::f(" %d", k);
	const std::string file = system::join(dir, name + ".vcvm");
	const bool before = system::exists(file);
	if (before && !putAside(file)) return notice(i.name + ": “" + name + "” is not replaced, the old one cannot be put aside", true);
	i.mw->save(file);
	notice(i.name + ": sound “" + name + "” saved" + (before ? ", the old one is in the Replaced folder" : ""));
}
bool Host::putAside(const std::string& path) {
	const std::string dir = system::join(system::getDirectory(path), "Replaced");
	system::createDirectories(dir);
	const std::time_t t = std::time(nullptr);
	char when[40];
	std::strftime(when, sizeof(when), "%Y-%m-%d %Hh%M %S", std::localtime(&t));
	return system::rename(path, system::join(dir, system::getStem(path) + " " + when + ".vcvm"));
}
void Host::loadSound(Item& i, const std::string& path) {
	try {
		i.mw->loadAction(path);
		notice(i.name + ": “" + system::getStem(path) + "” (Ctrl+Z to go back)");
	}
	catch (Exception& e) {
		notice(std::string("Sound refused: ") + e.what(), true);
	}
}

// ----------------------------------------------------------------- sessions

struct Quiet {  // the card fades out while the machines change under it
	Quiet() { if (get().audio) get().audio->quiet(true); }
	~Quiet() { get().soundAt = system::getTime() + 0.25; }  // the first blocks of a new session cost four times theirs
};
static std::string sessionsDir() {
	const std::string d = asset::user("Sessions");
	system::createDirectories(d);
	return d;
}
static std::string copiesDir() { return asset::user("Sessions/Automatic copies"); }
static std::string copyPath(const std::string& name) {
	system::createDirectories(copiesDir());
	const std::time_t t = std::time(nullptr);
	char when[40];
	std::strftime(when, sizeof(when), "%Y-%m-%d %Hh%M %S", std::localtime(&t));
	return system::join(copiesDir(), std::string(when) + " " + name + ".vcv");
}
void Host::keepLast() {
	if (!system::exists(system::join(APP->patch->autosavePath, "patch.json"))) return;
	try {
		system::archiveDirectory(copyPath("Last session"), APP->patch->autosavePath, 1);
	}
	catch (std::exception& e) {
		WARN("Copy of the last session: %s", e.what());
	}
}
// Extended paths need absolute names and backslashes, including for the archive reader.
static std::string sessionPath(const std::string& path) {
#ifdef _WIN32
	if (path.size() >= 255 && path.compare(0, 4, "\\\\?\\") != 0) {
		std::error_code ec;
		auto p = std::filesystem::absolute(std::filesystem::u8path(path), ec);
		if (!ec) {
			const auto full = p.lexically_normal().make_preferred().u8string();
			return full.compare(0, 2, "\\\\") == 0 ? "\\\\?\\UNC\\" + full.substr(2) : "\\\\?\\" + full;
		}
	}
#endif
	return path;
}
// UI thread. In particular, keep serving GRAINE's file requests while the
// loader and the audio callback finish the notes. Never hold an engine lock here.
bool Host::genReady() {
	bool ready = true;
	for (const Item& i : items)
		if (auto* m = dynamic_cast<Instrument*>(i.m))
			if (!m->isBypassed() && m->genWriting.load(std::memory_order_acquire)) {
				m->serviceGenSave();
				ready = false;
			}
	return ready;
}
bool Host::waitForGen(bool closing) {
	const double start = system::getTime();
	// Give the audio thread a chance to take a just-posted gesture.
	const auto frame = APP->engine->getFrame();
	while (audio && APP->engine->getFrame() < frame + 64 && system::getTime() - start < 0.2)
		system::sleep(0.002);
	while (!genReady()) {
		const double left = (closing ? 3. : 60.) - (system::getTime() - start);
		if (left <= 0.) {
			if (!closing) notice("GEN is still waiting. Session not saved", true);
			return false;
		}
		system::sleep(std::min(0.004, left));
	}
	return true;
}
/// The session written beside, then put in its place: a crash or a full disk leaves the file of before. Throws.
static void writeSession(const std::string& path) {
	const std::string beside = path + ".tmp";
	try {
		APP->patch->save(beside);
		// The archive does not say that the disk was full: it is cut short.
		std::error_code none;
		const auto dir = std::filesystem::u8path(system::getAbsolute(path)).parent_path();  // space() of an empty path ends the application
		if (!dir.empty() && std::filesystem::space(dir, none).available < (uint64_t(4) << 20) && !none) throw Exception("the disk is full, the file of before is as it was");
		if (!system::rename(beside, path)) throw Exception("the file cannot be replaced");
	}
	catch (...) {
		system::remove(beside);
		throw;
	}
}
/// A copy of the session as it is now, when it differs from the last copy: what
/// is turned on the Push or the XL is in no Undo, so nothing says "not saved".
void Host::keepCopy() {
	static std::string last;
	if (items.empty() || (items.size() == 1 && items[0].core) || !genReady()) return;
	try {
		APP->patch->saveAutosave();
		const std::vector<uint8_t> now = system::readFile(system::join(APP->patch->autosavePath, "patch.json"));
		std::string text(now.begin(), now.end());
		if (text == last) return;
		APP->engine->prepareSave(), APP->patch->saveAutosave();  // the loops and the takes, beside patch.json
		system::archiveDirectory(copyPath(APP->patch->path.empty() ? "Untitled" : system::getStem(APP->patch->path)), APP->patch->autosavePath, 1);
		last = std::move(text);
		std::vector<std::string> all = copies();
		uint64_t bytes = 0;
		for (size_t k = 0; k < all.size(); k++) {
			bytes += system::getFileSize(all[k]);
			if (k >= 60 || (k > 0 && bytes > (uint64_t(2) << 30))) system::remove(all[k]);  // 60, and 2 GB
		}
	}
	catch (std::exception& e) {
		WARN("Copy of the session: %s", e.what());
	}
}
/// A session that has its file is written there by itself when it changed
/// (beside, then put in its place: a crash never leaves half a file).
void Host::autoSave() {
	static std::string last, lastPath;
	const std::string path = APP->patch->path;
	if (!autoSaveOn || path.empty() || !system::exists(path) || !genReady()) return;
	try {
		APP->patch->saveAutosave();
		const std::vector<uint8_t> now = system::readFile(system::join(APP->patch->autosavePath, "patch.json"));
		std::string text(now.begin(), now.end());
		if (path == lastPath && text == last) return;
		writeSession(path);
		last = std::move(text), lastPath = path;
		APP->history->setSaved();
		INFO("Session saved by itself: %s", path.c_str());
	}
	catch (std::exception& e) {
		WARN("Automatic save: %s", e.what());
		notice("The session no longer saves itself: " + std::string(e.what()), true);
	}
}
std::vector<std::string> Host::copies() const {
	std::vector<std::string> v;
	if (system::isDirectory(copiesDir()))
		for (const std::string& p : system::getEntries(copiesDir()))
			if (system::getExtension(p) == ".vcv") v.push_back(p);
	std::sort(v.rbegin(), v.rend());  // the names begin with the date: the last one first
	return v;
}
/// Where Save writes: the file opened when the application wrote it. A patch of
/// VCV Rack is never written over, an automatic copy neither: they are saved under the same name in Sessions, never over another one.
static void keepRackPatches() {
	std::string& p = APP->patch->path;
	if (p.empty()) return;
	const bool copy = system::getDirectory(p) == copiesDir();
	if (!copy && missing().empty() && (ours() || system::getDirectory(p) == sessionsDir())) return;
	std::string stem = system::getStem(p);
	if (copy && stem.size() > 20) stem = stem.substr(20);  // without its date
	std::string to = system::join(sessionsDir(), stem + ".vcv");
	for (int k = 2; system::exists(to); k++) to = system::join(sessionsDir(), stem + string::f(" (%d).vcv", k));
	p = to;
}
static void sayMissing(Host& h, const std::string& done) {
	const auto& m = missing();
	if (m.empty()) return h.notice(done);
	std::string s = done + ". Left out (not in this app): ";
	for (size_t i = 0; i < m.size() && i < 6; i++) s += (i ? ", " : "") + m[i].substr(m[i].find(" / ") + 3);
	if (m.size() > 6) s += string::f(" and %d more", int(m.size()) - 6);
	h.notice(s);
}
static bool newer(const char* v, const std::string& supported) {
	if (!v) return false;
	int a[3] = {}, b[3] = {};
	std::sscanf(v, "%d.%d.%d", a, a+1, a+2);
	std::sscanf(supported.c_str(), "%d.%d.%d", b, b+1, b+2);
	return std::lexicographical_compare(b, b+3, a, a+3);
}
std::string Host::checkSession(json_t* root) {
	if (!json_is_object(root)) return "missing or damaged patch.json";
	for (const char* key : {"version", "sylveVersion"})
		if (json_t* v = json_object_get(root, key); v && (!json_is_string(v) || !json_string_length(v))) return "invalid version";
	if (newer(json_string_value(json_object_get(root, "sylveVersion")), SYLVE_VERSION)) return "requires a newer Sylve";
	if (newer(json_string_value(json_object_get(root, "version")), APP_VERSION)) return "newer Rack format";
	const bool sylve = json_is_true(json_object_get(root, "sylve"));
	json_t* modules = json_object_get(root, "modules");
	if (!json_array_size(modules)) return "no machines";
	std::set<int64_t> ids;
	bool found = false;
	size_t i;
	json_t* m;
	json_array_foreach(modules, i, m) {
		const char* p = json_string_value(json_object_get(m, "plugin"));
		const char* n = json_string_value(json_object_get(m, "model"));
		json_t* id = json_object_get(m, "id");
		if (!p || !*p || !n || !*n || ((id || sylve) && (!json_is_integer(id) || json_integer_value(id) < 0 || !ids.insert(json_integer_value(id)).second)))
			return "damaged machine list";
		auto* model = plugin::getModel(p, n);
		if (!model && sylve) return "machine unavailable in this version";
		if (!model) continue;  // VCV Rack imports only the supported machines
		found = true;
		if (newer(json_string_value(json_object_get(m, "version")), model->plugin->version)) return "newer machine version";
		if (json_t* params = json_object_get(m, "params")) {
			if (!json_is_array(params)) return "damaged settings";
			size_t k;
			json_t* value;
			json_array_foreach(params, k, value)
				if (!json_is_integer(json_object_get(value, "id")) || !json_is_number(json_object_get(value, "value"))) return "damaged setting";
		}
		if (json_t* pos = json_object_get(m, "pos"); pos && (!json_is_number(json_array_get(pos, 0)) || !json_is_number(json_array_get(pos, 1)))) return "damaged machine position";
		if (json_t* data = json_object_get(m, "data"); data && !json_is_object(data)) return "damaged machine data";
	}
	if (json_t* cables = json_object_get(root, "cables")) {
		if (!json_is_array(cables)) return "damaged cables";
		json_array_foreach(cables, i, m) {
			for (const char* key : {"inputModuleId", "outputModuleId", "inputId", "outputId"})
				if (!json_is_integer(json_object_get(m, key))) return "damaged cable";
			if (sylve && (!ids.count(json_integer_value(json_object_get(m, "inputModuleId"))) || !ids.count(json_integer_value(json_object_get(m, "outputModuleId"))))) return "missing cable endpoint";
		}
	}
	for (const char* key : {"arrangement", "arrangementTake"}) {
		json_t* song = json_object_get(root, key);
		if (!song) continue;
		const auto bar = json_integer_value(json_object_get(song, "bar")), len = json_integer_value(json_object_get(song, "len"));
		json_t* lanes = json_object_get(song, "lanes");
		if (bar < 24 || bar > 960 || len <= 0 || len > 100000000 || !json_is_array(lanes)) return "damaged arrangement";
		json_array_foreach(lanes, i, m)
			if (!json_is_string(json_object_get(m, "kind")) || !json_is_integer(json_object_get(m, "id")) || !json_is_string(json_object_get(m, "ev"))) return "damaged arrangement lane";
	}
	return found ? "" : "no supported machines";
}

// Read once, including module files. Keep the live autosave until the staged
// directory is complete. A failed copy or rename never reaches fromJson().
static bool replaceSession(Host& h, const std::string& path, bool rackFolder = false) {
	namespace fs = std::filesystem;
	const auto live = fs::u8path(APP->patch->autosavePath);
	const auto work = live.parent_path() / ("opening-" + std::to_string(random::u64()));
	std::error_code ec;
	if (!fs::create_directory(work, ec)) return h.notice("Cannot prepare the session", true), false;
	const auto stage = work / "incoming", backup = work / "previous";
	DEFER({ if (!fs::exists(backup, ec)) fs::remove_all(work, ec); });
	try {
		const auto src = fs::u8path(path);
		if (rackFolder) {
			if (!fs::is_regular_file(src / "patch.json")) throw Exception("No VCV Rack autosave found");
			fs::copy(src, stage, fs::copy_options::recursive | fs::copy_options::skip_symlinks);
		}
		else {
			fs::create_directory(stage);
			std::ifstream f(src, std::ios::binary);
			if (!f) throw Exception("File missing or unreadable");
			if ((f >> std::ws).peek() == '{') fs::copy_file(src, stage / "patch.json");
			else system::unarchiveToDirectory(path, stage.u8string());
		}
		json_error_t error{};
		json_t* root = core::jsonRead((stage / "patch.json").u8string(), &error);
		DEFER({json_decref(root);});
		if (const auto why = Host::checkSession(root); !why.empty()) throw Exception("%s", why.c_str());
		if (!h.waitForGen()) return false;
		if (path != APP->patch->path) h.autoSave();
		h.keepCopy();
		Quiet q;
		auto* patch = APP->patch;
		const std::string oldPath = patch->path;
		json_t* previous = patch->toJson();
		DEFER({json_decref(previous);});
		if (fs::exists(live)) fs::rename(live, backup);
		bool installed = false;
		try {
			fs::rename(stage, live);
			installed = true;
			noteMissing(root);
			patch->fromJson(root);
			arrangementLoad(root);
		}
		catch (...) {
			if (installed) fs::rename(live, stage);
			if (fs::exists(backup)) fs::rename(backup, live);
			if (installed) {
				noteMissing(previous);
				patch->fromJson(previous);
				arrangementLoad(previous);
				patch->path = oldPath;
				h.refresh();
			}
			throw;
		}
		fs::remove_all(backup, ec);
		return true;
	}
	catch (const std::exception& e) {
		h.notice(std::string(rackFolder ? "Import failed: " : "Session refused: ") + e.what(), true);
		return false;
	}
}
bool Host::importRack() {
	const std::string local = localAppData();
	if (local.empty()) return notice("VCV Rack folder unavailable", true), false;
	if (!replaceSession(*this, system::join(local, "Rack2/autosave"), true)) return false;
	APP->patch->path = "", firstRun = false;
	refresh();
	sayMissing(*this, "Rack imported");
	raiseAt = system::getTime() + 2.0;
	return true;
}
void Host::raise() {
	raiseAt = 0.0;
	int n = 0;
	for (Item& i : items)
		if (core && i.ch.level >= 0 && core->m->params[i.ch.level].getValue() < 0.01f) APP->engine->setParamValue(core->m, i.ch.level, 0.7f), n++;
	if (n) noticeText += string::f(". %d fader%s at zero raised", n, n > 1 ? "s" : ""), noticeAt = system::getTime();
}
void Host::newSession() {
	if (!waitForGen()) return;
	autoSave(), keepCopy();
	Quiet q;
	APP->patch->clear();
	APP->patch->clearAutosave();
	refresh();
	for (const char* s : {"PushCore", "Foret", "Racine", "Canopee", "Chant", "Session"}) add(s), refresh();
	APP->history->clear();  // Ctrl+Z does not take its machines away
	APP->history->setSaved();
	notice("New session");
}
bool Host::startSession() {
	if (!replaceSession(*this, asset::system("res/start.vcv"))) return false;
	APP->patch->path = "", firstRun = false;  // a copy: Save asks for its name
	APP->history->setSaved();
	refresh();
	notice("Turn anything: Ctrl+Z goes back");
	return true;
}
void Host::open(const std::string& requested) {
	const std::string path = sessionPath(requested);
	if (!replaceSession(*this, path)) return;
	APP->patch->path = path, firstRun = false;
	APP->patch->pushRecentPath(path);
	keepRackPatches();
	appeng::AudioTracks::get().place(APP->patch->path, recordings());  // its sounds are beside it
	APP->history->setSaved();
	sayMissing(*this, "Session “" + system::getStem(path) + "” opened");
	refresh(), keepCopy();  // as it was, before anything is turned
}
void Host::openDialog() {
	osdialog_filters* f = osdialog_filters_parse("Session or Rack patch (.vcv):vcv");
	char* p = osdialog_file(OSDIALOG_OPEN, sessionsDir().c_str(), nullptr, f);
	osdialog_filters_free(f);
	if (!p) return;
	const std::string path = p;
	std::free(p);
	open(path);
}
static bool write(Host& h, const std::string& requested) {
	const std::string path = sessionPath(requested);
	if (!h.waitForGen()) return false;
	const bool sounds = appeng::AudioTracks::get().moveTo(path, appeng::Arrangement::get().song);  // what was recorded goes with it
	try {
		writeSession(path);
	}
	catch (std::exception& e) {
		return h.notice(std::string("Session not saved: ") + e.what(), true), false;
	}
	APP->patch->path = path;
	APP->patch->pushRecentPath(path);
	APP->history->setSaved();
	if (!sounds) h.notice("Session saved, but a recording of its audio tracks could not be copied beside it (is the disk full?): it is still read where it was", true);
	else h.notice("Session “" + system::getStem(path) + "” saved");
	return true;
}
void Host::save() {
	if (APP->patch->path.empty()) return saveAs();
	write(*this, APP->patch->path);
}
void Host::saveAs() {
	osdialog_filters* f = osdialog_filters_parse("Session (.vcv):vcv");
	const std::string name = APP->patch->path.empty() ? "Session.vcv" : system::getFilename(APP->patch->path);
	char* p = osdialog_file(OSDIALOG_SAVE, sessionsDir().c_str(), name.c_str(), f);
	osdialog_filters_free(f);
	if (!p) return;
	std::string path = p;
	std::free(p);
	if (system::getExtension(path) != ".vcv") path += ".vcv";
	write(*this, path);
}
std::string Host::sessionName() const {
	const std::string& p = APP->patch->path;
	return (APP->history->isSaved() ? "" : "• ") + (p.empty() ? std::string("Untitled") : system::getStem(p));
}

// ----------------------------------------------------------------- settings

void Host::loadSettings() {
	json_error_t err;
	json_t* j = core::jsonRead(asset::user("sylve.json"), &err);
	system::removeRecursively(asset::user("removed"));  // (setAside)
	firstRun = !j;
	push::encoderPercent() = 80;
	push::trial23() = false;
	push::machineColour() = [](const char* slug) -> uint32_t { const Known* k = known(slug); return k ? k->color : 0; };  // on the display of a Push 2 or 3
	if (!j) return;
	if (json_t* a = json_object_get(j, "autoSave")) autoSaveOn = json_is_true(a);
	DEFER({json_decref(j);});
	if (json_t* v = json_object_get(j, "quantum")) appeng::settings().quantum = json_integer_value(v);
	if (json_t* v = json_object_get(j, "threads")) appeng::settings().threads = json_integer_value(v);
	if (json_t* v = json_object_get(j, "fps")) fps = json_number_value(v);
	if (json_t* v = json_object_get(j, "recSelf")) recSelf = json_is_true(v);
	if (json_t* v = json_object_get(j, "followPush")) followPush = json_is_true(v);
	if (json_t* v = json_object_get(j, "push23")) push::trial23() = json_is_true(v);
	if (json_t* v = json_object_get(j, "door")) door = json_is_true(v);
	if (json_t* v = json_object_get(j, "obs")) obs = json_is_true(v);
	if (json_t* v = json_object_get(j, "helpFrench")) helpFrench = json_is_true(v);
	if (json_t* v = json_object_get(j, "helpWidth")) helpWidth = math::clamp(float(json_number_value(v)), 280.f, 560.f);
	if (json_t* v = json_object_get(j, "deckHeight")) deckHeight = math::clamp(float(json_number_value(v)), 0.f, 2000.f);
	if (json_t* v = json_object_get(j, "notesHeight")) notesHeight = math::clamp(float(json_number_value(v)), 0.f, 2000.f);
	if (json_t* v = json_object_get(j, "deckPage")) deckAt = math::clamp(int(json_integer_value(v)), 0, 7);
	if (json_t* v = json_object_get(j, "deckShut")) deckShut = json_is_true(v);
	if (json_t* v = json_object_get(j, "panels")) panels = json_is_true(v);
	if (json_t* v = json_object_get(j, "uiScale")) uiScale = math::clamp(float(json_number_value(v)), 0.75f, 3.f);
	if (json_t* v = json_object_get(j, "encoders")) push::encoderPercent() = math::clamp(int(json_integer_value(v)), 20, 100);
	if (json_t* v = json_object_get(j, "recFolder")) recOpt.folder = json_string_value(v);
	if (json_t* v = json_object_get(j, "recFloat")) recOpt.float32 = json_is_true(v);
	if (json_t* v = json_object_get(j, "recOnBar")) recOpt.onBar = json_is_true(v);
	if (json_t* v = json_object_get(j, "rewindMinutes")) rewind->minutes = math::clamp(int(json_integer_value(v)), 0, 15);
	if (json_t* v = json_object_get(j, "rewindAll")) rewindAll = json_is_true(v);
	if (json_t* v = json_object_get(j, "recBars")) recOpt.bars = json_integer_value(v);
	if (json_t* v = json_object_get(j, "audioOffset")) appeng::AudioTracks::get().trim = math::clamp(int(json_integer_value(v)), -20000, 20000);
	if (json_t* v = json_object_get(j, "midiKeyboard")) keys::midi = json_string_value(v);
	if (json_t* v = json_object_get(j, "midiInKey")) keys::asPlayed = !json_is_true(v);
	control::load(json_object_get(j, "controllers"));
	if (json_t* v = json_object_get(j, "version")) before = json_string_value(v);
	if (json_t* v = json_object_get(j, "audio"))
		if (audio) audio->load(v);
}
void Host::push23(bool on) {
	push::trial23() = on;
	if (core) appcore::push23Look(core->m);
	notice(on ? "Push 2 and 3: written from Ableton's document, never tried on a real one yet. Something may light or read wrong; switch it off here if so"
	          : "Push 2 and 3: left alone again, their lights and colours given back");
}
void Host::saveSettings() {
	json_t* j = json_object();
	json_object_set_new(j, "quantum", json_integer(appeng::settings().quantum));
	json_object_set_new(j, "threads", json_integer(appeng::settings().threads));
	json_object_set_new(j, "fps", json_real(fps));
	json_object_set_new(j, "autoSave", json_boolean(autoSaveOn));
	json_object_set_new(j, "recSelf", json_boolean(recSelf));
	json_object_set_new(j, "followPush", json_boolean(followPush));
	json_object_set_new(j, "push23", json_boolean(push::trial23()));
	json_object_set_new(j, "door", json_boolean(door));
	json_object_set_new(j, "obs", json_boolean(obs));
	json_object_set_new(j, "helpFrench", json_boolean(helpFrench));
	json_object_set_new(j, "helpWidth", json_real(helpWidth));
	json_object_set_new(j, "deckHeight", json_real(deckHeight));
	json_object_set_new(j, "notesHeight", json_real(notesHeight));
	json_object_set_new(j, "deckPage", json_integer(deckAt));
	json_object_set_new(j, "deckShut", json_boolean(deckShut));
	json_object_set_new(j, "uiScale", json_real(uiScale));
	json_object_set_new(j, "panels", json_boolean(panels));
	json_object_set_new(j, "encoders", json_integer(push::encoderPercent()));
	json_object_set_new(j, "recFolder", json_string(recOpt.folder.c_str()));
	json_object_set_new(j, "recFloat", json_boolean(recOpt.float32));
	json_object_set_new(j, "recOnBar", json_boolean(recOpt.onBar));
	json_object_set_new(j, "rewindMinutes", json_integer(rewind->minutes));
	json_object_set_new(j, "rewindAll", json_boolean(rewindAll));
	json_object_set_new(j, "recBars", json_integer(recOpt.bars));
	json_object_set_new(j, "audioOffset", json_integer(appeng::AudioTracks::get().trim.load()));
	json_object_set_new(j, "midiKeyboard", json_string(keys::midi.c_str()));
	json_object_set_new(j, "midiInKey", json_boolean(!keys::asPlayed));
	json_object_set_new(j, "controllers", control::save());
	json_object_set_new(j, "version", json_string(SYLVE_VERSION));
	if (audio) json_object_set_new(j, "audio", audio->save());
	const std::string p = asset::user("sylve.json");
	if (core::jsonWrite(j, p + ".tmp", JSON_INDENT(2))) system::rename(p + ".tmp", p);
	json_decref(j);
}
}  // namespace host
