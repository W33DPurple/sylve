#pragma once
#include <rack.hpp>
#include <string>
#include <vector>
namespace shell {
/// The application's window: the machines on the left, the one chosen in the
/// middle, the deck (mixer, sounds, recording, settings) at the bottom.
rack::app::Scene* create();
void select(int64_t moduleId);
void page(int deck);      // 0 mixer, 1 sounds, 2 recording, 3 settings, 4 XL and macros, 5 keyboard, -1 closed
void rackView(bool on);   // every machine and its cables, or the one chosen
void gallery(bool open);
void feedback(bool open);  // the window that writes to the author
int64_t current();        // the machine chosen
int64_t played();         // the one the keyboard plays: the machine chosen, else the one that has the Push
// the first time (Welcome.cpp)
void welcome(bool open);
rack::widget::Widget* createWelcome();
void tour(bool open, int hint = 0);  // the hints, one after the other
bool tourOpen();
rack::widget::Widget* createTour();
void hintShown(int hint);             // what it speaks of is brought on the screen
rack::math::Rect hintAim(int hint);   // and where it is, in the window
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
void arrangementShake(int a, int b, int c);
bool arrangementTest();   // tests: moves kept, played back, compared, one step a frame. true = over
// the page of the links (Liens.cpp), in place of the panel
void links(bool open);
rack::widget::Widget* createLinks();
rack::widget::Widget* createBanner();  // over the panels while a source is armed
void linksShown(bool on);
bool linksOpen();
int linksTab(int tab);    // 0 modulation, 1 notes, 2 sound
bool linkArmed();
bool linksUndo(bool redo);
void linksShake(int a, int b, int c);  // tests: one thing at random
bool linksTest();         // tests: a link made, dosed, cut, undone, one a frame. true = over
void disarm();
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
