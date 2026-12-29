#pragma once
// (v3-live, 2026-11-23) SETS, the Rack side: the files of the sets
// (Documents\Rack2\PushRack\sets: "SET 01.json" ... "SET 32.json", their names
// in "names.json"), the modules of the rack, Rack's engine. What it decides
// is core/LiveSets.hpp (pure, tested); Push Core (core/PushCore.cpp) owns one
// RackSets and calls service() from its widget's step() (the UI thread) or,
// under Rack -h, from its own thread.
//
// THREADS. The audio thread only touches the Lander's atomics and reads the
// Shelf. Everything else is service()'s: reading a file and parsing it (a
// worker thread: a rack of nine machines is a few MB of JSON), finding the
// modules, writing a set (moduleToJson on this thread, like Rack's autosave;
// the dump and the disk on a worker thread), and putting a set in place:
// Rack's engine->moduleFromJson(), one module at a time, each under the
// engine's lock for as long as that module reads its state (the audio does
// not wait for the disk nor for the parse: they were done before).
#include "../plugin.hpp"
#include "LiveSets.hpp"
#include "JsonFile.hpp"
#include "Rate.hpp"  // (trous) setsLanded()
#include "Instrument.hpp"  // (lot 1212 jointures) RECOLTE IN: its loops beside the set

#include <algorithm>
#include <atomic>
#include <cstring>
#include <ctime>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace livesets {

struct RackSets {
	Lander lander;
	ShelfBox shelf;
	std::string folder;
	/// Push Core's own keys and params out of its saved state (the player's
	/// MIDI ports, the recorder, the sync, the sets...): called on the copy that
	/// is about to be put in place, the UI thread, with Core's module JSON.
	std::function<void(json_t* moduleJ)> keepCoreOwn;
	/// After a set is in place (the UI thread): Core writes what it now is to the log.
	std::function<void(int slot)> onLanded;
	/// Says what happened (the UI thread): Core shows it on the Push when
	/// `saidSerial` moves.
	enum Said { S_NONE = 0, S_SAVED, S_ERASED, S_WRITE_FAILED, S_READ_FAILED, S_LANDED, S_NOTHING, S_BUSY };
	std::atomic<int> saidWhat{S_NONE};
	std::atomic<int> saidSlot{-1};
	std::atomic<uint32_t> saidSerial{0};
	std::atomic<int> modulesLanded{0};
	std::atomic<int> modulesLeftOut{0};
	std::atomic<int> modulesExtra{0};  // (v6, L11) machines of the rack the set does not hold (they play on)
	// (v10 console) RECOLTE does not travel with a set: its loops are WAV files
	// of the patch, a set held only its knobs (the lengths and scenes changed,
	// the old loops stayed). It keeps everything; this says how many did.
	std::atomic<int> modulesKept{0};  // (travels(), LiveSets.hpp)
	std::atomic<float> lastLandMs{0.f};  // how long the last set took to be put in place
	// (lot 1212 jointures, chaine M4) RECOLTE IN: a set saved now holds RECOLTE
	// and its loops (Push Core's SETS pad; saved in its "record"). `nowInfo`:
	// the tempo and key the set is saved at, for the line of the SETS page.
	std::atomic<bool> takesIn{false};
	/// (corrlis, S3) The machines whose recordings the set in place does not hold (a
	/// set of before, a recall undone): they play those of now. Written before GO.
	char audioOfNow[48] = {};
	std::function<std::string()> nowInfo;
	// (lot 0812C live, ANALYSE_0712 D4) HOLD ON SET: the modules the player
	// keeps playing through a recall (the bridge between two songs: a drone
	// of BRUME, ORAGE's frozen reverb, LUCIOLE). Push Core writes them (its
	// thread), prepare() reads them (the UI thread); -1 = a free place.
	static constexpr int kHeldMax = 16;
	std::atomic<int64_t> held[kHeldMax];
	std::atomic<int> modulesHeld{0};  // how many the last recall left playing
	bool isHeld(int64_t id) const {
		for (const auto& h : held)
			if (id >= 0 && h.load(std::memory_order_relaxed) == id)
				return true;
		return false;
	}
	RackSets() {
		for (auto& h : held)
			h.store(-1, std::memory_order_relaxed);
	}

	~RackSets() {
		if (loader_.joinable())
			loader_.join();
		if (saver_.joinable())
			saver_.join();
		if (loadJ_)
			json_decref(loadJ_);
		dropPrepared();
	}

	/// The UI thread (or Rack -h's thread), often (every frame).
	void service(engine::Engine* eng, Module* core) {
		if (!eng || folder.empty())
			return;
		if (!scanned_) {
			scanned_ = true;
			scan();
		}
		// A set written: its worker done.
		if (saveDone_.exchange(false)) {
			if (saver_.joinable())
				saver_.join();
			int s = saveSlot_;
			if (s == kBeforeSlot) {  // (corr flux F2) the set of before: written, nothing to say
				if (saveOk_) {
					beforePath_ = beforeWriting_;
					hasBefore.store(true, std::memory_order_release);
					pruneBefore();
				}
				saveSlot_ = -1;
			}
			else {
			scan();
			if (saveOk_) {
				lander.saved.store(s, std::memory_order_release);
				tell(S_SAVED, s);
			}
			else
				tell(S_WRITE_FAILED, s);
			}
		}
		int sv = lander.saveAsk.exchange(-1, std::memory_order_acq_rel);
		if (sv >= 0 && sv < kSets)
			save(eng, sv);
		int er = lander.eraseAsk.exchange(-1, std::memory_order_acq_rel);
		if (er >= 0 && er < kSets)
			erase(er);
		// GO first: a set prepared is put in place before anything else is read.
		int g = lander.go.load(std::memory_order_acquire);
		if (g >= 0 && g == preparedSlot_)
			land(eng, core, g);
		// The file of the set asked: read on a worker thread, then matched here.
		int a = lander.asked.load(std::memory_order_acquire);
		if (loadDone_.exchange(false)) {
			if (loader_.joinable())
				loader_.join();
			json_t* j = loadJ_;
			loadJ_ = nullptr;
			int slot = loadSlot_;
			loadSlot_ = -1;
			if (j && slot == a)
				prepare(eng, core, j, slot);
			else if (!j && slot == a) {
				lander.failed.store(slot, std::memory_order_release);
				tell(S_READ_FAILED, slot);
			}
			if (j)
				json_decref(j);
		}
		// (A set just put in place is still `asked` until the audio thread takes it.)
		bool landing = lander.landed.load(std::memory_order_acquire) >= 0;
		if (a >= 0 && !landing && a != preparedSlot_ && loadSlot_ < 0 && !loader_.joinable()) {
			dropPrepared();
			lander.ready.store(-1, std::memory_order_release);
			// (corr flux F2) What plays now, kept before it goes (the set of before
			// read is the one written by the recall before this one).
			beforeLoad_ = beforePath_;
			if (a != kBeforeSlot || !beforeLoad_.empty())
				saveBefore(eng);
			if (a == kBeforeSlot && beforeLoad_.empty()) {
				lander.failed.store(a, std::memory_order_release);
				tell(S_READ_FAILED, a);
			}
			else
				load(a);
		}
		else if (a < 0 && preparedSlot_ >= 0 && lander.go.load(std::memory_order_relaxed) < 0) {
			dropPrepared();  // taken back: its memory goes
			lander.ready.store(-1, std::memory_order_release);
		}
	}
	/// The name of a slot as the shelf knows it (any thread: the published copy).
	const char* nameOf(int slot) const {
		const Shelf& s = shelf.read();
		if (slot == kBeforeSlot)  // (corr flux F2)
			return "BEFORE";
		return slot >= 0 && slot < kSets ? s.name[slot] : "";
	}
	/// (corr flux F2) A set of before is written (Shift + Undo on SETS can put it back).
	std::atomic<bool> hasBefore{false};
	/// (corr flux F2, tests) The file of the set of before, "" = none yet.
	const std::string& beforePath() const { return beforePath_; }
	/// The UI thread (the menu): give slot `slot` a name.
	void rename(int slot, const char* name) {
		if (slot < 0 || slot >= kSets)
			return;
		char clean[kNameLen + 1];
		cleanName(name, slot, clean, sizeof(clean));
		names_[slot] = clean;
		writeNames();
		scan();
	}
	bool busySaving() const { return saver_.joinable(); }

private:
	bool scanned_ = false;
	std::string names_[kSets];
	std::string beforePath_, beforeWriting_, beforeLoad_;  // (corr flux F2)
	// reading
	std::thread loader_;
	std::atomic<bool> loadDone_{false};
	int loadSlot_ = -1;
	json_t* loadJ_ = nullptr;
	// prepared
	struct Item {
		int64_t id;
		plugin::Model* model;
		json_t* j;  // owned
		bool takes = false;  // (lot 1212 jointures) its loops staged: handed over after its state
	};
	std::vector<Item> prepared_;
	int preparedSlot_ = -1;
	// writing
	std::thread saver_;
	std::atomic<bool> saveDone_{false};
	int saveSlot_ = -1;
	bool saveOk_ = false;

	void tell(int what, int slot) {
		saidSlot.store(slot, std::memory_order_relaxed);
		saidWhat.store(what, std::memory_order_relaxed);
		saidSerial.fetch_add(1, std::memory_order_release);
	}
	std::string pathOf(int slot) const {
		char f[24];
		fileName(slot, f, sizeof(f));
		return system::join(folder, f);
	}
	void dropPrepared() {
		for (Item& it : prepared_)
			if (it.j)
				json_decref(it.j);
		prepared_.clear();
		preparedSlot_ = -1;
	}
	/// (lot 1212 jointures) Where the loops of module `id` of set `slot` go: "SET 03 takes/<id>".
	std::string takesDir(int slot, int64_t id) const {
		char f[32];
		std::snprintf(f, sizeof(f), "SET %02d takes", slot + 1);
		return system::join(system::join(folder, f), std::to_string(id));
	}
	std::string infos_[kSets];
	void readNames() {
		for (std::string& n : infos_)
			n.clear();
		for (std::string& n : names_)
			n.clear();
		json_error_t err;
		json_t* j = core::jsonRead(system::join(folder, "names.json"), &err);
		if (!j)
			return;
		json_t* a = json_object_get(j, "names");
		for (int s = 0; s < kSets; s++) {
			json_t* v = json_array_get(a, s);
			if (json_is_string(v))
				names_[s] = json_string_value(v);
			json_t* in = json_array_get(json_object_get(j, "info"), s);  // (lot 1212 jointures)
			if (json_is_string(in))
				infos_[s] = json_string_value(in);
		}
		json_decref(j);
	}
	void writeNames() {
		system::createDirectories(folder);
		json_t* j = json_object();
		json_t* a = json_array();
		for (int s = 0; s < kSets; s++)
			json_array_append_new(a, json_string(names_[s].c_str()));
		json_object_set_new(j, "names", a);
		json_t* inf = json_array();  // (lot 1212 jointures) each set's date, tempo, key
		for (int s = 0; s < kSets; s++)
			json_array_append_new(inf, json_string(infos_[s].c_str()));
		json_object_set_new(j, "info", inf);
		std::string tmp = system::join(folder, "names.json.tmp");
		if (core::jsonWrite(j, tmp, JSON_INDENT(1)))
			system::rename(tmp, system::join(folder, "names.json"));
		json_decref(j);
	}
	/// The folder looked at: which slots hold a set, their names.
	void scan() {
		readNames();
		Shelf& b = shelf.back();
		b = Shelf();
		if (system::isDirectory(folder))
			for (const std::string& p : system::getEntries(folder)) {
				std::string f = system::getFilename(p);
				int s = slotOfFile(f.c_str());
				if (s >= 0 && system::isFile(p))
					b.has[s] = true;
			}
		for (int s = 0; s < kSets; s++) {
			cleanName(names_[s].c_str(), s, b.name[s], sizeof(b.name[s]));
			std::snprintf(b.info[s], sizeof(b.info[s]), "%s", infos_[s].c_str());  // (lot 1212 jointures)
		}
		shelf.publish();
	}
	static bool ours(Module* m) {
		return m && m->model && m->model->plugin == pluginInstance;
	}
	static std::string slugOf(Module* m) { return m->model->plugin->slug + "/" + m->model->slug; }

	/// (corr flux F2) What plays, before a recall: the same writer as a save
	/// (moduleToJson here, the disk on a worker thread), into .trash.
	void saveBefore(engine::Engine* eng) {
		if (saver_.joinable())
			return;  // a save is being written: this recall keeps no set of before
		save(eng, kBeforeSlot);
	}
	/// The name of a set of before: "AVANT RAPPEL 20261214-213005.json".
	std::string beforeFile() {
		std::string trash = system::join(folder, ".trash");
		system::createDirectories(trash);
		char f[64];
		std::time_t t = std::time(nullptr);
		std::tm tmv{};
#ifdef _WIN32
		localtime_s(&tmv, &t);
#else
		localtime_r(&t, &tmv);
#endif
		std::snprintf(f, sizeof(f), "AVANT RAPPEL %04d%02d%02d-%02d%02d%02d.json", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour,
		              tmv.tm_min, tmv.tm_sec);
		return system::join(trash, f);
	}
	/// The newest kBeforeKept sets of before stay in .trash.
	void pruneBefore() {
		std::string trash = system::join(folder, ".trash");
		std::vector<std::string> mine;
		for (const std::string& p : system::getEntries(trash))
			if (system::getFilename(p).rfind("AVANT RAPPEL ", 0) == 0)
				mine.push_back(p);
		std::sort(mine.begin(), mine.end());  // the date in the name: oldest first
		for (size_t i = 0; i + kBeforeKept < mine.size(); i++)
			if (mine[i] != beforePath_)
				system::remove(mine[i]);
	}
	/// Every PushRack module of the rack, as Rack saves it, into slot `slot`
	/// ((corr flux F2) kBeforeSlot: into .trash, nothing named, nothing said).
	void save(engine::Engine* eng, int slot) {
		if (saver_.joinable()) {
			tell(S_BUSY, slot);  // the last one is still being written
			return;
		}
		const bool before = slot == kBeforeSlot;
		json_t* root = json_object();
		json_object_set_new(root, "pushrackSet", json_integer(1));
		char when[32];
		std::time_t t = std::time(nullptr);
		std::tm tmv;
#ifdef _WIN32
		localtime_s(&tmv, &t);
#else
		localtime_r(&t, &tmv);
#endif
		std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", &tmv);
		json_object_set_new(root, "saved", json_string(when));
		const bool takes = !before && takesIn.load(std::memory_order_relaxed);
		if (takes)
			json_object_set_new(root, "takes", json_true());  // (lot 1212 jointures)
		json_t* mods = json_array();
		int n = 0;
		for (int64_t id : eng->getModuleIds()) {
			Module* m = eng->getModule(id);
			if (!ours(m) || !travels(slugOf(m), takes))  // (v10) RECOLTE keeps its own (lot 1212: unless RECOLTE IN)
				continue;
			if (takes && !travels(slugOf(m)))
				if (Instrument* inst = dynamic_cast<Instrument*>(m))
					inst->setTakesWrite(takesDir(slot, id));  // its loops, beside the set
			json_t* mj = eng->moduleToJson(m);
			if (!mj)
				continue;
			if (!before && travels(slugOf(m)))  // (corrlis, S3) its recordings beside the set, said in its JSON (even none)
				if (Instrument* inst = dynamic_cast<Instrument*>(m))
					if (inst->setAudio() && inst->setTakesWrite(takesDir(slot, id)))
						json_object_set_new(mj, "setAudio", json_true());
			json_array_append_new(mods, mj);
			n++;
		}
		if (!before) {  // (lot 1212 jointures) the SETS page says its date, tempo and key
			char line[48];
			std::string what = nowInfo ? nowInfo() : std::string();
			infoText(when, what.c_str(), takes, line, sizeof(line));
			infos_[slot] = line;
		}
		json_object_set_new(root, "modules", mods);
		if (n == 0) {
			json_decref(root);
			if (!before)
				tell(S_NOTHING, slot);
			return;
		}
		std::string path;
		if (before) {  // (corr flux F2)
			path = beforeWriting_ = beforeFile();
		}
		else {
		if (names_[slot].empty()) {  // a slot saved for the first time keeps its default name
			char d[kNameLen + 1];
			defaultName(slot, d, sizeof(d));
			names_[slot] = d;
		}
		writeNames();  // (lot 1212 jointures) its line (date, tempo, key) too
		system::createDirectories(folder);
		trashCopy(slot);  // (v6, L2) the set it replaces kept in .trash, its date in the name
		path = pathOf(slot);
		}
		saveSlot_ = slot;
		saveOk_ = false;
		saver_ = std::thread([this, root, path]() {
			std::string tmp = path + ".tmp";
			bool ok = core::jsonWrite(root, tmp, JSON_COMPACT) && system::rename(tmp, path);
			json_decref(root);
			saveOk_ = ok;
			saveDone_.store(true, std::memory_order_release);
		});
	}
	/// (v6, L2 / L12) Where set `slot` goes in .trash: "SET 03 20261123-142501.json"
	/// (one version a number, overwritten, before).
	std::string trashPath(int slot) {
		std::string trash = system::join(folder, ".trash");
		system::createDirectories(trash);
		char f[48];
		std::time_t t = std::time(nullptr);
		std::tm tmv{};
#ifdef _WIN32
		localtime_s(&tmv, &t);
#else
		localtime_r(&t, &tmv);
#endif
		std::snprintf(f, sizeof(f), "SET %02d %04d%02d%02d-%02d%02d%02d.json", slot + 1, tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour,
		              tmv.tm_min, tmv.tm_sec);
		return system::join(trash, f);
	}
	/// A copy of set `slot` (if there is one) into .trash, before it is written over.
	void trashCopy(int slot) {
		std::string p = pathOf(slot);
		if (system::isFile(p))
			system::copy(p, trashPath(slot));
	}
	void erase(int slot) {
		std::string p = pathOf(slot);
		if (!system::isFile(p))
			return;
		if (!system::rename(p, trashPath(slot))) {  // (v6, L12) refused (OneDrive, an antivirus): said
			tell(S_WRITE_FAILED, slot);
			return;
		}
		names_[slot].clear();
		infos_[slot].clear();  // (lot 1212 jointures)
		writeNames();
		scan();
		tell(S_ERASED, slot);
	}
	void load(int slot) {
		loadSlot_ = slot;
		std::string path = slot == kBeforeSlot ? beforeLoad_ : pathOf(slot);  // (corr flux F2)
		loader_ = std::thread([this, path]() {
			json_error_t err;
			json_t* j = core::jsonRead(path, &err);
			if (j && !json_is_array(json_object_get(j, "modules"))) {
				json_decref(j);
				j = nullptr;
			}
			loadJ_ = j;
			loadDone_.store(true, std::memory_order_release);
		});
	}
	/// Where each module of the file goes; Core's own keys kept; the module ids
	/// of the rack scenes moved to the modules they now mean.
	void prepare(engine::Engine* eng, Module* core, json_t* root, int slot) {
		dropPrepared();
		audioOfNow[0] = 0;
		const bool takes = json_is_true(json_object_get(root, "takes"));  // (lot 1212 jointures) RECOLTE IN
		json_t* mods = json_object_get(root, "modules");
		std::vector<Mod> saved, live;
		std::vector<json_t*> savedJ;
		for (size_t i = 0; i < json_array_size(mods); i++) {
			json_t* mj = json_array_get(mods, i);
			json_t* id = json_object_get(mj, "id");
			json_t* pl = json_object_get(mj, "plugin");
			json_t* mo = json_object_get(mj, "model");
			if (!json_is_integer(id) || !json_is_string(pl) || !json_is_string(mo))
				continue;
			Mod m;
			m.id = json_integer_value(id);
			m.model = std::string(json_string_value(pl)) + "/" + json_string_value(mo);
			if (!travels(m.model, takes))
				continue;  // (v10) RECOLTE keeps its own (lot 1212: unless the set holds it)
			saved.push_back(m);
			savedJ.push_back(mj);
		}
		std::vector<Module*> liveM;
		int kept = 0;
		for (int64_t id : eng->getModuleIds()) {
			Module* m = eng->getModule(id);
			if (!ours(m))
				continue;
			Mod l;
			l.id = id;
			l.model = slugOf(m);
			if (!travels(l.model, takes)) {
				kept++;  // (v10) RECOLTE: left as it plays
				continue;
			}
			live.push_back(l);
			liveM.push_back(m);
		}
		std::vector<int> to = match(saved, live);
		int left = 0;
		int heldNow = 0;  // (lot 0812C live) HOLD ON SET: left as it plays, its part of the set unused
		std::vector<bool> heldHit(live.size(), false);
		std::vector<std::pair<int64_t, int64_t>> heldMoved;  // its links in the set still mean it
		for (size_t s = 0; s < saved.size(); s++)
			if (to[s] >= 0 && isHeld(live[to[s]].id)) {
				heldHit[static_cast<size_t>(to[s])] = true;
				if (saved[s].id != live[to[s]].id)
					heldMoved.push_back({saved[s].id, live[to[s]].id});
				to[s] = -2;
				heldNow++;
			}
		Item coreItem{-1, nullptr, nullptr};
		std::vector<std::pair<int64_t, int64_t>> moved;  // saved id -> rack id
		for (size_t s = 0; s < saved.size(); s++) {
			if (to[s] < 0) {
				left += to[s] == -1 ? 1 : 0;  // (lot 0812C live) -2: held, not left out
				continue;
			}
			if (saved[s].id != live[to[s]].id)
				moved.push_back({saved[s].id, live[to[s]].id});
		}
		moved.insert(moved.end(), heldMoved.begin(), heldMoved.end());
		for (size_t s = 0; s < saved.size(); s++) {
			if (to[s] < 0)
				continue;
			Module* m = liveM[to[s]];
			json_t* j = json_deep_copy(savedJ[s]);
			// Rack's own: the module keeps its place, its id, its neighbours.
			json_object_del(j, "id");
			json_object_del(j, "leftModuleId");
			json_object_del(j, "rightModuleId");
			json_object_del(j, "pos");
			Item it{m->id, m->model, j};
			if (takes && !travels(saved[s].model))  // (lot 1212 jointures) its loops read now, before GO
				if (Instrument* inst = dynamic_cast<Instrument*>(m))
					it.takes = inst->setTakesStage(takesDir(slot, saved[s].id));
			if (travels(saved[s].model))  // (corrlis, S3) the recordings of the set, or (none kept in it) said
				if (Instrument* inst = dynamic_cast<Instrument*>(m))
					if (const int has = inst->setAudio()) {
						if (json_is_true(json_object_get(j, "setAudio")))
							it.takes = inst->setTakesStage(takesDir(slot, saved[s].id));
						else if (has == 2) {
							const size_t at = std::strlen(audioOfNow);
							std::snprintf(audioOfNow + at, sizeof(audioOfNow) - at, "%s%s", at ? ", " : "", inst->pushName());
						}
					}
			if (Instrument* inst = dynamic_cast<Instrument*>(m))  // (corr flux F4) GRAINE's new files read now, before GO
				if (inst->setFilesStage(j))
					it.takes = true;
			if (!moved.empty())
				remapIds(j, m == core, moved);  // (v6, L10) every link by number, not only Core's scenes
			if (core && m != core && m->model == core->model && keepCoreOwn)
				keepCoreOwn(j);  // (v6) a second Push Core keeps its own ports, sync and recorder too
			if (m == core) {
				if (keepCoreOwn)
					keepCoreOwn(j);
				if (!moved.empty())
					remapScenes(j, moved);
				coreItem = it;
			}
			else
				prepared_.push_back(it);
		}
		if (coreItem.j)
			prepared_.push_back(coreItem);  // Core last: its rack scenes speak of the machines
		modulesLeftOut.store(left, std::memory_order_relaxed);
		modulesKept.store(kept, std::memory_order_relaxed);
		modulesHeld.store(heldNow, std::memory_order_relaxed);
		{
			std::vector<bool> hit = heldHit;  // (lot 0812C live) a module held is not "extra"
			for (int t : to)
				if (t >= 0)
					hit[static_cast<size_t>(t)] = true;
			int extra = 0;
			for (bool h : hit)
				extra += h ? 0 : 1;
			modulesExtra.store(extra, std::memory_order_relaxed);
		}
		preparedSlot_ = slot;
		lander.ready.store(slot, std::memory_order_release);
	}
	/// (v6, L10) The links by module id a module saved, matched to the modules
	/// of this rack: "module" / "moduleId" anywhere (SEVE's targets, Knobs,
	/// Core's mix menu), the lanes of ORAGE's knobs ("lanes": [id, slot, fine]),
	/// CHANT's "target", Core's console ("consoleMixer", "consoleAux") and pins
	/// ("play": session / console / orage, [id, slot]). A set from another rack
	/// (or a machine removed and put back: a new id) lost them all but Core's scenes.
	static int64_t movedId(int64_t id, const std::vector<std::pair<int64_t, int64_t>>& moved) {
		for (const auto& mv : moved)
			if (mv.first == id)
				return mv.second;
		return id;
	}
	static void remapInt(json_t* o, const char* key, const std::vector<std::pair<int64_t, int64_t>>& moved) {
		json_t* v = json_object_get(o, key);
		if (json_is_integer(v))
			json_object_set_new(o, key, json_integer(movedId(json_integer_value(v), moved)));
	}
	static void remapFirst(json_t* arr, const std::vector<std::pair<int64_t, int64_t>>& moved) {
		for (size_t i = 0; i < json_array_size(arr); i++) {
			json_t* a = json_array_get(arr, i);
			json_t* id = json_array_get(a, 0);
			if (json_is_array(a) && json_is_integer(id))
				json_array_set_new(a, 0, json_integer(movedId(json_integer_value(id), moved)));
		}
	}
	static void remapWalk(json_t* x, const std::vector<std::pair<int64_t, int64_t>>& moved, int depth) {
		if (depth > 8 || !x)
			return;
		if (json_is_object(x)) {
			remapInt(x, "module", moved);
			remapInt(x, "moduleId", moved);
			if (json_t* lanes = json_object_get(x, "lanes"))
				if (json_object_get(x, "keep"))  // ORAGE's knobs only (Steps' lanes are other things)
					remapFirst(lanes, moved);
			const char* key;
			json_t* v;
			json_object_foreach(x, key, v) {
				if (json_is_object(v) || json_is_array(v))
					remapWalk(v, moved, depth + 1);
			}
		}
		else if (json_is_array(x)) {
			for (size_t i = 0; i < json_array_size(x); i++) {
				json_t* v = json_array_get(x, i);
				if (json_is_object(v) || json_is_array(v))
					remapWalk(v, moved, depth + 1);
			}
		}
	}
	static void remapIds(json_t* moduleJ, bool isCore, const std::vector<std::pair<int64_t, int64_t>>& moved) {
		json_t* data = json_object_get(moduleJ, "data");
		if (!json_is_object(data))
			return;
		remapWalk(data, moved, 0);
		json_t* model = json_object_get(moduleJ, "model");
		if (json_is_string(model) && std::strcmp(json_string_value(model), "Chant") == 0)
			remapInt(data, "target", moved);
		if (isCore) {
			remapInt(data, "consoleMixer", moved);
			remapInt(data, "consoleAux", moved);
			// (corr 2212) The KEEPs of the rack's GEN: ids in a text ("... k=12,99 h=...").
			json_t* rg = json_object_get(data, "rackGen");
			if (json_is_string(rg)) {
				const std::string was = json_string_value(rg);
				const size_t k = was.find(" k=");
				if (k != std::string::npos) {
					const size_t from = k + 3, to = std::min(was.find(' ', from), was.size());
					std::string ids;
					const char* p = was.c_str() + from;
					const char* stop = was.c_str() + to;
					while (p < stop) {
						char* end = nullptr;
						const long long v = std::strtoll(p, &end, 10);
						if (end == p)
							break;
						ids += (ids.empty() ? "" : ",") + std::to_string(movedId(v, moved));
						p = *end == ',' ? end + 1 : end;
					}
					json_object_set_new(data, "rackGen", json_string((was.substr(0, from) + ids + was.substr(to)).c_str()));
				}
			}
			if (json_t* play = json_object_get(data, "play"))
				for (const char* k : {"session", "console", "orage"})
					remapFirst(json_object_get(play, k), moved);
		}
	}
	/// A set from another rack: the ids of its rack scenes ("sceneMap") are those
	/// of the modules it was saved with; they become those of the modules matched.
	static void remapScenes(json_t* coreJ, const std::vector<std::pair<int64_t, int64_t>>& moved) {
		json_t* data = json_object_get(coreJ, "data");
		json_t* arr = data ? json_object_get(data, "sceneMap") : nullptr;
		json_t* own = data ? json_object_get(data, "chOwners") : nullptr;  // (corrjeu) the machine of each channel
		for (size_t i = 0; i < json_array_size(own); i++)
			for (const auto& mv : moved)
				if (json_integer_value(json_array_get(own, i)) == mv.first) {
					json_array_set_new(own, i, json_integer(mv.second));
					break;
				}
		json_t* seats = data ? json_object_get(data, "chSeats") : nullptr;  // (voies) [channel, place, machine, by hand]
		for (size_t i = 0; i < json_array_size(seats); i++) {
			json_t* o = json_array_get(seats, i);
			for (const auto& mv : moved)
				if (json_is_array(o) && json_integer_value(json_array_get(o, 2)) == mv.first) {
					json_array_set_new(o, 2, json_integer(mv.second));
					break;
				}
		}
		for (size_t i = 0; i < json_array_size(arr); i++) {
			json_t* o = json_array_get(arr, i);
			json_t* id = json_object_get(o, "id");
			if (!json_is_integer(id))
				continue;
			for (const auto& mv : moved)
				if (json_integer_value(id) == mv.first) {
					json_object_set_new(o, "id", json_integer(mv.second));
					break;
				}
		}
	}
	/// GO: each module given its state, Core last.
	void land(engine::Engine* eng, Module* core, int slot) {
		(void)core;
		int n = 0;
		double t0 = system::getTime(), longest = 0.0;
		std::string longestName;
		for (Item& it : prepared_) {
			Module* m = eng->getModule(it.id);
			if (!m || m->model != it.model)
				continue;  // gone since (removed by hand)
			double a = system::getTime();
			try {
				Landing landing;  // (corr flux F1) the machines know a set is put in place
				eng->moduleFromJson(m, it.j);
				if (it.takes)
					if (Instrument* inst = dynamic_cast<Instrument*>(m))
						inst->setTakesCommit();  // (lot 1212 jointures) RECOLTE IN: the set's loops
				n++;
			}
			catch (Exception& e) {
				WARN("PushRack SETS: %s", e.what());
			}
			catch (std::exception& e) {  // (v6) a dataFromJson's own: not up to Rack (it crashed)
				WARN("PushRack SETS: %s", e.what());
			}
			catch (...) {
				WARN("PushRack SETS: a module refused its state");
			}
			double d = system::getTime() - a;
			if (d > longest) {
				longest = d;
				longestName = m->model->slug;
			}
		}
		core::setsLanded().fetch_add(1, std::memory_order_relaxed);  // (trous) the machines' bars counted as Core's again
		// How long the audio may have waited, at most, for each module (the log).
		double took = (system::getTime() - t0) * 1000.0;
		lastLandMs.store(static_cast<float>(took), std::memory_order_relaxed);
		INFO("PushRack SETS: SET %02d in place, %d modules in %.1f ms (longest %s, %.2f ms, the engine's lock included)", slot + 1, n,
		     took, longestName.c_str(), longest * 1000.0);
		if (onLanded)
			onLanded(slot);
		modulesLanded.store(n, std::memory_order_relaxed);
		dropPrepared();
		lander.ready.store(-1, std::memory_order_release);
		lander.landed.store(slot, std::memory_order_release);
		tell(S_LANDED, slot);
	}
};

}  // namespace livesets
