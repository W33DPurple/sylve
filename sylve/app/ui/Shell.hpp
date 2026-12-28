#pragma once
#include "../engine/Film.hpp"
#include <rack.hpp>
#include <memory>
#include <string>
#include <vector>
namespace shell {
/// The application's window: the machines on the left, the one chosen in the
/// middle, the deck (mixer, sounds, recording, settings) at the bottom.
rack::app::Scene* create();
void select(int64_t moduleId);
void page(int deck);      // 0 mixer, 1 sounds, 2 recording, 3 settings, 4 XL and macros, 5 keyboard, 6 notes, 7 MIDI controllers, -1 closed
void rackView(bool on);   // every machine and its cables, or the one chosen
void gallery(bool open);
void feedback(bool open);  // the window that writes to the author
int64_t current();        // the machine chosen
// the last gesture made, on a machine or on the window (Undo.cpp)
void undoLook();          // once a frame, after the machines
void undoLast(bool redo);
bool undoCan(bool redo);
int64_t played();         // the one the keyboard plays: the machine chosen, else the one that has the Push
// the first time (Welcome.cpp)
void welcome(bool open);
rack::widget::Widget* createWelcome();
void tour(bool open, int hint = 0);  // the hints, one after the other
bool tourOpen();
rack::widget::Widget* createTour();
void hintShown(int hint);             // what it speaks of is brought on the screen
rack::math::Rect hintAim(int hint);   // and where it is, in the window
/// Where a word is on the screen (Spot.cpp): a row of the menu open, a button, a word of a panel. `nth` from 1; `in`: only there.
bool spot(const std::string& word, rack::math::Rect& out, int nth = 1, rack::widget::Widget* in = nullptr, rack::math::Rect* wheel = nullptr);  // not seen but further in a page: `out`, and over what to turn the wheel
/// The shape of the mouse until it moves: 1 what it is on is dragged up and down, 2 sideways, 3 it opens something.
void cursor(int shape);
void refit();             // the panel at its best size again
// the page NOTES of the deck (Notes.cpp)
rack::widget::Widget* createNotes();
void notesShown(bool on);
std::string notesOf(int step);  // tests: the notes of a step (from 1) in the grid shown, "C4 E4 G4"
// the bar over the panel, the list of its sounds (Bar.cpp)
rack::widget::Widget* createBar();
bool nextPage();          // of the tab of the panel shown; false: one only
bool barWanted();         // the machine shown has something to say on it
void machineMore(rack::ui::Menu* m, int64_t id);  // what its panel does not show
rack::widget::Widget* createSoundList();
bool soundListOpen();
void soundList(bool open);
/// The button `word` of the bar of a machine's panel: is it there; pressed; its tooltip.
bool panelButton(int64_t id, const char* word, bool press = false, std::string* tip = nullptr);
// the help of the machine shown, beside its panel (Help.cpp)
rack::widget::Widget* createHelp();
rack::widget::Widget* createLight();  // over the window: what a word of the help speaks of
bool helpOpen();
void help(bool open);
rack::math::Rect helpBox();
std::string helpWords();  // tests: the bold words of its card that nothing on the screen answers for
std::string helpSaid();   // tests: what the last example said
bool panelSays(const std::string& word, std::string& out);  // tests: what a control of the panel shown says (appcore::Spots::says)
int helpTry(int n);        // tests: its Nth example (0: put back). How many it has
// the page KEYBOARD of the deck (Play.cpp)
rack::widget::Widget* createPlay();
void playShown(bool on);
bool playOpen();
bool playKey(const rack::widget::Widget::HoverKeyEvent& e);
// the page of the arrangement (Arrangement.cpp), in place of the panel too
void arrangement(bool open);
rack::widget::Widget* createArrangement();
void arrangementShown(bool on);
bool arrangementOpen();
bool arrangementKey(const rack::widget::Widget::HoverKeyEvent& e);
void arrangementStep();   // each frame, open or not: what is played is kept
void arrangementLay(const std::string& path, int track, int bar);  // tests: a file dropped on the song; track -1: a new one
std::string arrangementAudio();                    // tests: what the audio tracks hold
void arrangementShake(int a, int b, int c);
bool arrangementTest();   // tests: moves kept, played back, compared, one step a frame. true = over
// the song written to files faster than it plays (Export.cpp)
void exportMenu(bool song, int32_t a, int32_t b);  // what to write, at the mouse: the song or the take; [a, b) ticks = the zone chosen, a == b: none
rack::widget::Widget* createExport();              // over the whole window while it writes
/// Not empty: why it cannot. a == b: all of it; `loop`: cut on its last bar line; `machines`: a file for each one too;
/// `w`, `h`: a film too, with the image of LUCIOLE at that size (Film.cpp).
std::string exportStart(bool song, int32_t a, int32_t b, bool loop, bool machines, const std::string& folder, const std::string& name, int w = 0, int h = 0);
std::shared_ptr<appeng::Film> makeFilm(int w, int h, bool float32);
void imageStep();                                  // each frame: LUCIOLE's image for OBS (Image.cpp)
void exportCancel();
bool exporting();
void exportStep();                                 // each frame
// the page MIDI of the deck (Midi.cpp): the controls learnt of any controller
rack::widget::Widget* createMidi();
void midiStep();                                   // each frame, after arrangementStep()
// the page of the links (Liens.cpp), in place of the panel
void links(bool open);
rack::widget::Widget* createLinks();
rack::widget::Widget* createBanner();  // over the panels while a source is armed
void linksShown(bool on);
bool linksOpen();
int linksTab(int tab);    // 0 modulation, 1 notes, 2 sound
bool linkArmed();
void linksShake(int a, int b, int c);  // tests: one thing at random
bool linksTest();         // tests: a link made, dosed, cut, undone, one a frame. true = over
void disarm();
// the page of CONFLUENCE (Decks.cpp), in place of its panel
rack::widget::Widget* createDecks();
bool decksHere();         // it is the machine chosen
void decksStep();         // each frame, seen or not: the files, what the decks give back
void decksClose();        // before the end
std::string decksSay();   // for the robot: a line a deck, what it plays, where, how fast
void decksPut(const std::string& file, int deck);
void decksModel(const std::string& file);  // the model of the stems, from the disk
void decksApart(int deck);
void decksDrop(int deck, bool notes);  // its separation given up, or its notes
void decksNotes(const std::string& file, int deck, const std::string& what, bool sixteenths);  // parts, melody, bass, drums
void decksPour(int deck, int bars, const std::string& part, int64_t machine);  // voice, drums, bass, rest; whole-melody, whole-bass, whole-drums
bool decksWait();         // a piece is being read
// the page SÈVE (Seve.cpp), in place of the panel too: one of the two at a time
void seve(bool open, int source = -1);
rack::widget::Widget* createSeve();
void seveShown(bool on, int source);
bool seveOpen();
void seveUndo(bool redo);
void seveShake(int a, int b, int c);
bool seveTest();          // tests: every tool of the page, checked on the module. true = over
struct SeveLink {         // what a source of SÈVE moves (Liens.cpp)
	int source;
	int64_t dev;
	int target;
	std::string machine, name, where;
	NVGcolor color;
	float amount;
	bool off;
	int curve;
};
std::vector<SeveLink> seveLinks();
void seveLinkSet(const SeveLink& l, float amount, bool off, bool going);
void linksOnSeve(int n);
void armSeve(int n);
NVGcolor seveColor(int n);
}
