#pragma once
// (2026-11-17, SONS3 jeu) The Rack side of TUNING and HUMAN: the patch (Push
// Core's keys, a machine's "pushFeel"), the Scala folder, the menus. The
// logic is in core/CoreJeu.hpp, core/Tuning.hpp and core/Feel.hpp.
//
// Patch keys (all absent = 12-TET and no HUMAN, as a patch of before):
//   Push Core   "jeuTuning" (the key of the tuning, absent = 12-TET),
//               "jeuHuman" (the rack's amount, absent = 0),
//               "jeuSceneTunings" ([null | key] a rack scene, absent = KEEP everywhere)
//   a machine   "pushFeel" {"own": -1 RACK | 0..1, "char", "take", "achar", "atake"}
//               (absent = RACK and the first player)
#include "../plugin.hpp"
#include "CoreJeu.hpp"
#include "Feel.hpp"
#include "Tuning.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace foret {
std::string sampleDocumentsFolder();  // instruments/SampleFolders.cpp: Windows' Documents
}

namespace jeurack {

// --- a machine's setting -----------------------------------------------------------------
inline void feelToJson(json_t* rootJ, const core::feel::Setting& f) {
	float own = f.own.load();
	uint32_t c = f.character.load(), t = f.take.load(), ac = f.anchorChar.load(), at = f.anchorTake.load();
	if (own < 0.f && c == 0 && t == 0 && ac == 0 && at == 0)
		return;  // as a machine of before
	json_t* o = json_object();
	json_object_set_new(o, "own", json_real(own));
	json_object_set_new(o, "char", json_integer(c));
	json_object_set_new(o, "take", json_integer(t));
	json_object_set_new(o, "achar", json_integer(ac));
	json_object_set_new(o, "atake", json_integer(at));
	json_object_set_new(rootJ, "pushFeel", o);
}
inline void feelFromJson(json_t* rootJ, core::feel::Setting& f) {
	f.own.store(core::feel::Setting::kRack);
	f.character.store(0);
	f.take.store(0);
	f.anchorChar.store(0);
	f.anchorTake.store(0);
	json_t* o = json_object_get(rootJ, "pushFeel");
	if (!o)
		return;
	if (json_t* v = json_object_get(o, "own")) {
		float x = static_cast<float>(json_number_value(v));
		f.own.store(x < 0.f ? core::feel::Setting::kRack : std::min(x, 1.f));
	}
	auto u = [o](const char* k) {
		json_t* v = json_object_get(o, k);
		return v ? static_cast<uint32_t>(json_integer_value(v)) : 0u;
	};
	f.character.store(u("char"));
	f.take.store(u("take"));
	f.anchorChar.store(u("achar"));
	f.anchorTake.store(u("atake"));
}

// --- Push Core's -----------------------------------------------------------------------------
inline void coreToJson(json_t* rootJ, const corejeu::CoreJeu& j) {
	if (std::strcmp(j.tuningKey, "equal") != 0)
		json_object_set_new(rootJ, "jeuTuning", json_string(j.tuningKey));
	if (j.rackHuman > 0.f)
		json_object_set_new(rootJ, "jeuHuman", json_real(j.rackHuman));
	if (j.humanStyle)  // (lot1512 son, 5) only when on
		json_object_set_new(rootJ, "jeuHumanStyle", json_true());
	bool any = false;
	for (int n = 0; n < session::kScenes; n++)
		if (j.sceneKey[n][0])
			any = true;
	if (any) {
		json_t* a = json_array();
		for (int n = 0; n < session::kScenes; n++)
			json_array_append_new(a, j.sceneKey[n][0] ? json_string(j.sceneKey[n]) : json_null());
		json_object_set_new(rootJ, "jeuSceneTunings", a);
	}
}
inline void coreFromJson(json_t* rootJ, corejeu::CoreJeu& j) {
	j.reset();
	if (json_t* v = json_object_get(rootJ, "jeuTuning"))
		if (const char* k = json_string_value(v))
			j.setTuningKey(k);
	if (json_t* v = json_object_get(rootJ, "jeuHuman")) {
		float h = static_cast<float>(json_number_value(v));
		j.rackHuman = h < 0.f ? 0.f : (h > 1.f ? 1.f : h);
	}
	if (json_t* v = json_object_get(rootJ, "jeuHumanStyle"))  // (lot1512 son, 5) absent: off
		j.humanStyle = json_is_true(v);
	if (json_t* a = json_object_get(rootJ, "jeuSceneTunings")) {
		size_t n = json_array_size(a);
		for (size_t i = 0; i < n && i < static_cast<size_t>(session::kScenes); i++)
			if (const char* k = json_string_value(json_array_get(a, i))) {
				std::snprintf(j.sceneKey[i], corejeu::kKeyLen, "%s", k);
				int t = core::tuning::indexOf(k);
				j.sceneTuning[i] = static_cast<int8_t>(t);  // -1: the file is not there (yet)
			}
	}
	j.sclSeen = static_cast<uint32_t>(core::tuning::scl().size());
}

// --- the Scala folder (UI thread) ------------------------------------------------------------
/// <Documents>\PushRack\Scales (made if absent, so that he finds where to put them).
inline std::string scalesFolder() {
	namespace fs = std::filesystem;
	std::string docs;
	try {
		docs = foret::sampleDocumentsFolder();
	}
	catch (...) {
		docs.clear();
	}
	fs::path base;
	if (!docs.empty())
		base = fs::u8path(docs);
#ifdef _WIN32
	else if (const wchar_t* home = _wgetenv(L"USERPROFILE"))  // wide: a profile "Hélène"
		base = fs::path(home) / "Documents";
#endif
	else
		return std::string();
	return (base / "PushRack" / "Scales").u8string();
}
/// The .scl files of the folder added to the library (the ones already
/// there stay). Never an exception out of here. `folder` empty = the user's.
inline int scanScales(const std::string& folder = std::string()) {
	namespace fs = std::filesystem;
	core::tuning::SclLibrary& lib = core::tuning::scl();
	std::string dir = folder.empty() ? scalesFolder() : folder;
	std::snprintf(lib.folder, sizeof(lib.folder), "%s", dir.c_str());
	lib.lastFound = lib.lastBad = 0;
	if (dir.empty())
		return 0;
	try {
		std::error_code ec;
		fs::path d = fs::u8path(dir);
		if (!fs::exists(d, ec))
			fs::create_directories(d, ec);
		std::vector<fs::path> files;
		for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
			std::string ext = it->path().extension().u8string();
			std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (ext == ".scl" && fs::is_regular_file(it->path(), ec) && fs::file_size(it->path(), ec) < 65536)
				files.push_back(it->path());
		}
		std::sort(files.begin(), files.end());
		for (const fs::path& p : files) {
			std::ifstream in(p, std::ios::binary);
			std::stringstream ss;
			ss << in.rdbuf();
			lib.lastFound++;
			if (lib.add(p.filename().u8string().c_str(), ss.str().c_str()) < 0)
				lib.lastBad++;
		}
	}
	catch (...) {
	}
	return lib.size();
}

// --- the menus -----------------------------------------------------------------------------
/// Push Core's menu: what it asks is taken on Core's audio thread (CoreJeu::publish).
inline void appendCoreMenu(Menu* menu, corejeu::CoreJeu* j) {
	corejeu::CoreJeu* asks = j;
	menu->addChild(createSubmenuItem("Tuning (micro-tonality)", core::tuning::nameOf(j->tuning), [asks, j](Menu* sub) {
		sub->addChild(createMenuLabel("Where the keys of Core's key sound: the mood picks the notes, the tuning their pitch."));
		sub->addChild(createMenuLabel("Push: Scales, encoder 3 (Shift = with its mood), or the pads of the row under the moods."));
		for (int f = 0; f < core::tuning::F_COUNT; f++) {
			sub->addChild(createSubmenuItem(core::tuning::familyName(f), "", [asks, j, f](Menu* m2) {
				int n = core::tuning::total();
				for (int i = 0; i < n; i++) {
					if (core::tuning::familyOf(i) != f)
						continue;
					std::string label = core::tuning::nameOf(i);
					if (i < core::tuning::kBuiltins)
						label += std::string("  -  ") + core::tuning::builtin(i).about;
					else
						label += std::string("  -  ") + core::tuning::scl().entry[i - core::tuning::kBuiltins].file;
					m2->addChild(createCheckMenuItem(label, "", [j, i]() { return j->tuning == i; },
					                                 [asks, i]() { asks->askTuning.store(i); }));
				}
				if (f == core::tuning::F_SCALA && core::tuning::scl().size() == 0)
					m2->addChild(createMenuLabel("No .scl file yet: put some in Documents\\PushRack\\Scales, then Rescan."));
			}));
		}
		sub->addChild(new MenuSeparator);
		sub->addChild(createMenuItem("Rescan Documents\\PushRack\\Scales", "", []() { scanScales(); }));
		sub->addChild(createMenuItem("Open the Scales folder", "", []() {
			std::string d = scalesFolder();
			if (!d.empty()) {
				scanScales(d);
				system::openDirectory(d);
			}
		}));
		const core::tuning::SclLibrary& lib = core::tuning::scl();
		char buf[96];
		std::snprintf(buf, sizeof(buf), "%d Scala file%s read (%d not a scale)", lib.size(), lib.size() == 1 ? "" : "s", lib.lastBad);
		sub->addChild(createMenuLabel(buf));
	}));
	char h[16];
	std::snprintf(h, sizeof(h), "%d%%", static_cast<int>(std::lround(j->rackHuman * 100.f)));
	menu->addChild(createSubmenuItem("Human (the rack's humanize)", h, [asks, j](Menu* sub) {
		sub->addChild(createMenuLabel("Timing and velocity of a player for the machines with a sequencer (their own HUMAN: RACK)."));
		static const int kSteps[] = {0, 10, 20, 35, 50, 75, 100};
		for (int p : kSteps) {
			char l[16];
			std::snprintf(l, sizeof(l), "%d%%", p);
			sub->addChild(createCheckMenuItem(l, "", [j, p]() { return static_cast<int>(std::lround(j->rackHuman * 100.f)) == p; },
			                                  [asks, p]() { asks->askHuman.store(static_cast<float>(p) / 100.f); }));
		}
	}));
}

/// A machine with a sequencer: its own HUMAN (the panel's menu).
inline void appendMachineMenu(Menu* menu, core::feel::Setting* f) {
	if (!f)
		return;
	int p = f->ownPercent();
	char h[16];
	if (p < 0)
		std::snprintf(h, sizeof(h), "RACK");
	else
		std::snprintf(h, sizeof(h), "%d%%", p);
	menu->addChild(createSubmenuItem("Human (humanize)", h, [f](Menu* sub) {
		sub->addChild(createMenuLabel("Push: Core's Scales page, encoder 5 (this machine focused). New = a new take, Shift + New = a new player."));
		sub->addChild(createCheckMenuItem("RACK (Push Core's Human)", "", [f]() { return f->followsRack(); },
		                                  [f]() { f->own.store(core::feel::Setting::kRack); }));
		static const int kSteps[] = {0, 10, 20, 35, 50, 75, 100};
		for (int q : kSteps) {
			char l[16];
			std::snprintf(l, sizeof(l), "%d%%", q);
			sub->addChild(createCheckMenuItem(l, "", [f, q]() { return f->ownPercent() == q; },
			                                  [f, q]() { f->own.store(static_cast<float>(q) / 100.f); }));
		}
		sub->addChild(new MenuSeparator);
		sub->addChild(createMenuItem("A new player (GEN of the feel)", "", [f]() { f->gen(static_cast<uint32_t>(random::u32())); }));
	}));
}

}  // namespace jeurack
