#pragma once
#include "../engine/Film.hpp"
#include <rack.hpp>
#include <memory>
#include <functional>
#include <string>
#include <vector>
namespace shell {
/// The application's window: the machines on the left, the one chosen in the
/// middle, the deck (mixer, sounds, recording, settings) at the bottom.
rack::app::Scene* create();
void select(int64_t moduleId);
void page(int deck);      // 0 mixer, 1 sounds, 2 recording, 3 settings, 4 XL and macros, 5 keyboard, 6 notes, 7 MIDI controllers, -1 closed
constexpr float kPageWide = 1684.f, kPageLow = 700.f;  // a machine's page, in its own units: how wide it is, the least it is high
int deckPage();           // the one open
void rackView(bool on);   // every machine, its page reduced (by the old panels: with the cables), or the one chosen
void gallery(bool open);
void feedback(bool open);  // the window that writes to the author
int64_t current();        // the machine chosen
// the last gesture made, on a machine or on the window (Undo.cpp)
void undoLook();          // once a frame, after the machines
void undoLast(bool redo);
void undoNotes(int64_t target, bool follow, const std::vector<int64_t>& writers);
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
bool notesCan(int64_t moduleId);  // that machine has a grid there
std::string notesOf(int step);  // tests: the notes of a step (from 1) in the grid shown, "C4 E4 G4"
// the bar over the panel, the list of its sounds (Bar.cpp)
rack::widget::Widget* createBar();
bool nextPage();          // of the tab of the panel shown; false: one only
rack::widget::Widget* createSceneLights();  // over the panel: its scenes, the one that waits, the empty ones
bool barWanted();         // the machine shown has something to say on it
void machineMore(rack::ui::Menu* m, int64_t id);  // what its panel does not show
rack::widget::Widget* createSoundList();
bool soundListOpen();
void soundList(bool open);
int seqOff(int64_t moduleId);       // the clock runs and its steps do not play: 1, seqOn() plays them; 2, asked, on the next bar; 0: they play, or the song wants its silence
void seqOn(int64_t moduleId);
const char* seqOffSays(int64_t moduleId);
void panic(int64_t moduleId = -1);  // silence now: what that machine holds, its tails; -1: every machine's, and Core's returns. The clock plays on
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
std::string arrangementCounter();
bool arrangementSpace();  // Space, the clock stopped and a song on the page: it plays from the white line. False: nothing to play there
std::string arrangementBlock(std::string& waits);  // the block whose notes are under the song, "A3  bars 5 to 8"; `waits`: why they cannot be seen yet
bool arrangementRests(int64_t moduleId);           // the song plays and stops that machine here
void arrangementToBlock();                         // the song plays from it
void arrangementStep();   // each frame, open or not: what is played is kept
void arrangementLay(const std::string& path, int track, int bar);  // tests: a file dropped on the song; track -1: a new one
std::string arrangementAudio();                    // tests: what the audio tracks hold
void arrangementSwap(int a, int b);                // two channels of the mixer have exchanged all they have: the audio tracks follow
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
/// A separate view of the same controls on a machine page. choice = twice the page source index + per-note bit.
struct LinkPanel {
	int tab = 0, source = -1, choice = -2;
	bool folded = false;
};
rack::widget::Widget* createLinkPanel();
void showLinkPanel(rack::widget::Widget* widget, int64_t id, LinkPanel* panel);
rack::widget::Widget* createBanner();  // over the panels while a source is armed
void linksShown(bool on);
bool linksOpen();
int linksTab(int tab);    // 0 modulation, 1 notes, 2 sound
bool linkArmed();
bool linkTaken();         // the page of the machine shows its own window on it: no banner, a knob is not the banner's
void linksShake(int a, int b, int c);  // tests: one thing at random
bool linksTest();         // tests: a link made, dosed, cut, undone, one a frame. true = over
void disarm();
// the page of CONFLUENCE (Decks.cpp), in place of its panel
rack::widget::Widget* createDecks();
// the page of the machine chosen (Page.cpp), in place of its panel
rack::widget::Widget* createPages();
rack::widget::Widget* createWall();   // every machine at once, its page reduced (the view RACK)
bool pageHere();          // it has one, and it is wanted; SÈVE's while SÈVE is open
bool pageEscape();        // a menu or a window of the page goes first: true, one went
std::string pageHint();   // what is under the mouse there, in a line; "": nothing to say
std::string pageAsk(const char* what);  // the robot: what a function of the page answers ("pageAudit")
bool pageKeys(const rack::widget::Widget::HoverKeyEvent& e);  // a value is typed there: the keys are its
bool pageText(uint32_t codepoint);
void busTurn(int bus, int k, float place);  // a bus of the sends: a setting (1 to 7), its type (0); with its Undo
void machineMenu(int64_t id);  // the menu of its name
void keyMenu();           // the key of every machine, at the mouse
void pagesClose();        // before the end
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
int decksFree();          // the first deck with nothing on it, -1: none
// "Find a sound" (Finder.cpp): the sound files of the disk, by a word or on a map
rack::widget::Widget* createFinder();
void finder(bool open);
std::string finderVoices(int family);  // FORET page, same groups as FIND
bool finderPutVoice(int64_t id, int voice);
bool finderOpen();
rack::widget::Widget* finderTop();  // the window, null while it is closed
bool finderKey(const rack::widget::Widget::HoverKeyEvent& e);
void finderClose();       // before the end: its threads
void finderOnly(const std::string& folder);  // tests: this folder, and no other
bool finderReady();       // tests: every file of it was heard
std::string finderSays();  // tests: the last one listened to, then a line a sound
// the page SÈVE (Seve.cpp), in place of the panel too: one of the two at a time
void seve(bool open, int source = -1);
rack::widget::Widget* createSeve();
void seveShown(bool on, int source);
bool seveOpen();
void seveUndo(bool redo);
void undoSeveRemoval(int64_t id);
bool seveRemovalNext(bool redo);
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
void linksOn(int tab);    // the window on this tab, 3: XL AND MACROS
std::string seveMachines();  // for the page of SÈVE: what a curve can move (seve::LinksDoor)
std::string seveGoals(const char* machine, const char* word);
void seveLinkMake(int source, int64_t machine, int target, float amount);
void armSeve(int n);
NVGcolor seveColor(int n);
// for the page of a machine (Page.cpp): its sources and links by numbers (Liens.cpp), a curve of SÈVE (Seve.cpp)
std::string pageSources(int64_t id);
std::string pageLinks(int64_t id, const std::function<int(int)>& cellOf);
void pageLink(int64_t id, int target, int source, float amount, int how, bool first);  // `how`: 1 = note by note, 2 = it takes the place of the other, 4 = off, and kept
int pageTakes(int64_t id);                            // the source armed, by its number here: the page takes it. -1: none
bool pageArmed(int64_t id, int target, float by, bool first);  // a knob dragged while a source is armed. false: it turns, as ever
float pageSource(int64_t id, int source);
std::string pageSourceSets(int64_t id, int source);
void pageSourceSet(int64_t id, int source, int n, float v, bool first);
void pageSourceEnd();
std::string seveAsk(const std::string& verb, const std::string& word, int n);  // a word to SÈVE, from any page
std::vector<float> seveCurve(int source);             // drawn: 128 values, -1 to 1; empty: it is no curve
void seveDraw(int source, const std::vector<float>& v);  // it becomes the curve drawn
}
