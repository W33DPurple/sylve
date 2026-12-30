#pragma once
// The application around the machines: sound card, recorder, sessions, sounds.
#include "../engine/AppEngine.hpp"
#include "../engine/Audio.hpp"
#include "../engine/Recorder.hpp"
#include "../engine/Rewind.hpp"
#include "../engine/Freeze.hpp"
#include "../../src/core/AppBridge.hpp"
#include <rack.hpp>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace host {
using rack::engine::Module;

struct Item {  // a machine on the screen
	int64_t id = -1;
	Module* m = nullptr;
	rack::app::ModuleWidget* mw = nullptr;
	std::string name;
	int nth = 0;  // among those of its kind, by their place in the rack: the list may be in another order
	NVGcolor color;
	bool aux = false;       // a guest: Turing, Chords...
	std::string guestOf;    // the machine it plays with, empty = none
	bool core = false, sounds = false;  // sounds: it has an audio output of its own
	appcore::Channel ch;
};

struct Host {
	appeng::AudioIo* audio = nullptr;
	appeng::Recorder* rec = nullptr;
	std::vector<Item> items;  // Core first, then as `order` says, then by place; refreshed at each frame
	std::vector<int64_t> order;  // the machines carried by hand in the list, all of them then; kept in the session
	std::map<int64_t, std::string> bands;  // the eight settings a hand put in the band of a page, by machine; kept in the session
	void carry(int64_t id, int64_t before);  // to its place in the list: before that one, -1 = the last. With its Undo
	Item* core = nullptr;
	Item* find(int64_t id);
	void refresh();
	/// SÈVE, always there: no machine of the list, a page of its own. m = null
	/// until keepSeve() has made it. A second one, of an old session, is a machine.
	Item seve;
	void keepSeve();  // once a frame: made when the session has none

	// what is recorded
	std::set<int64_t> armed;  // machines; Core = the master
	appeng::Recorder::Options recOpt;
	bool record();                    // the armed ones (none = the master); false: error in `notice`
	bool recordOnly(int64_t id);
	std::string recordings() const;
	// the last minutes, kept all the time
	appeng::Rewind* rewind = nullptr;
	bool rewindAll = false;  // each machine too
	std::vector<std::string> caught;  // the last files written
	bool rewindSave(int bars, double seconds);
	// a machine frozen: a loop of its sound in its place
	std::map<int64_t, std::unique_ptr<appeng::Frozen>> frozen;
	void freeze(int64_t id, int bars);
	void thaw(int64_t id);
	const appeng::Frozen* ice(int64_t id) const;  // null: it plays by itself
	void keep();  // at each frame, after refresh()
	/// Taken away, or switched off and on: its sound goes down first (20 ms), no click.
	void remove(int64_t id);
	void toggle(int64_t id);
	double leftAt = 0.0;
	void selfRecord(double now);
	bool selfOn = false;
	double playedAt = 0.0;
	double soundAt = 0.0;  // when the card is heard again after a change of session
	std::map<int64_t, bool> leaving;  // true: taken away

	// machines
	Module* add(const std::string& slug);
	/// A guest (Turing, Chords...) right against a machine: on its right, else on
	/// its left. Alone at the end when `hostId` takes none (said in the notice).
	Module* addGuest(const std::string& slug, int64_t hostId);
	bool takes(const Item& i, const std::string& slug) const;
	/// A guest already there goes beside another machine; hostId -1: alone, at the end of its row. False: no room (said).
	bool seat(int64_t id, int64_t hostId);
	// sounds: a .vcvm a sound, in Sons/<machine>/
	std::string soundDir(const Item& i) const;
	std::vector<std::string> sounds(const Item& i) const;  // full paths
	void saveSound(Item& i, std::string name, bool over = false);  // `over`: the one of that name is replaced
	void loadSound(Item& i, const std::string& path);
	bool putAside(const std::string& path);  // a sound's file goes to the folder Replaced, beside

	// sessions (.vcv)
	void newSession();
	bool startSession();  // the one shipped (res/start.vcv): four machines that play, untitled
	void open(const std::string& path);
	void openDialog();
	void save();
	void saveAs();
	bool importRack();  // the rack open in VCV Rack, copied; Rack's files are only read
	static std::string checkSession(json_t* root);
	std::string sessionName() const;
	bool genReady();
	bool waitForGen(bool closing = false);
	void autoSave();  // the session into its own file, when it has one and changed
	bool autoSaveOn = true;
	void keepCopy();  // of the session, dated, in Sessions/Copies automatiques (the last 60)
	void keepLast();  // the session left the last time, before a file is opened in its place
	std::vector<std::string> copies() const;  // full paths, the last one first

	/// What stops the sound (the cross, Ctrl+N) while the clock or REC runs: refused once,
	/// said in red; the same thing again within 3 seconds goes through.
	bool sureToStop(int what, const char* again);
	void notice(std::string s, bool bad = false);
	std::string noticeText;
	bool noticeBad = false;
	double noticeAt = -100.0;

	void loadSettings();
	void saveSettings();
	bool firstRun = false;
	std::string before;   // the version that wrote sylve.json, "" = 1.0
	bool door = false;  // Porte.hpp
	bool obs = false;   // Obs.hpp
	double raiseAt = 0.0;  // after an import: the faders left at zero in Rack go up, once the channels are known
	void raise();
	float fps = 40.f, uiScale = 1.f;
	bool panels = false;  // the machines by their old panels, not by their pages
	bool recSelf = false;     // the master is recorded from each Play to ten seconds after Stop
	bool followPush = true;  // the panel shown is the machine the Push goes to
	void push23(bool on);    // a Push 2 or 3 is looked for too (push/Push23.hpp, a trial), or left alone
	bool helpOpen = false;    // closed at every start: it comes when asked for (H)
	bool helpFrench = false;
	float helpWidth = 350.f, deckHeight = 0.f, notesHeight = 0.f;  // 0: as it comes
	int deckAt = 0;         // the page of the deck opened last
	bool deckShut = false;  // folded: its tabs only
};
Host& get();
std::string localAppData();  // %LOCALAPPDATA% in UTF-8, "" = none
void installTap();  // before the first machine
std::string label(rack::plugin::Model* m);  // "FORÊT"
NVGcolor color(rack::plugin::Model* m);
bool isAux(const std::string& slug);  // a guest: Turing, Chords, Keys, Steps, Chance, Grain, Keybed, Knobs
const char* about(const std::string& slug);  // one line
}  // namespace host
