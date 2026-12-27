#pragma once
// The DJ controllers, for CONFLUENCE: known by the name of their port (res/dj/controllers.txt, from the mappings
// of Mixxx), with what the player taught or corrected (Confluence/controllers.txt in the user's folder). The ports
// are those of Keys.cpp; they are open while a table is in the session.
#include "../../src/machines/confluence/Confluence.hpp"
#include <rack.hpp>
#include <string>
#include <vector>

namespace dj {
// --- UI thread. A port: its name by keys::bare
void step(bool here, const confluence::View& v, const float* set);  // each frame; `here`: a table is in the session; its settings, by their numbers
bool known(const std::string& port);              // a DJ controller: it plays the decks, not the notes
bool wants(const std::string& port);              // to be open now
struct Seen { std::string port, model; bool open = false; };
std::vector<Seen> seen();                         // the DJ controllers plugged in, those taught
std::vector<std::string> models();
void choose(const std::string& port, const std::string& model);  // "" = by its name again
void flip(const std::string& port);               // its tempo faders the other way
bool flipped(const std::string& port);
void forget(const std::string& port);             // what was taught
struct Word { const char* key; const char* name; int args; };  // args > 0: 1..args
const std::vector<Word>& words();                 // what a control can do
void learn(int word, int deck, int arg);          // the next control touched does it; word < 0: no more
bool learning();
std::string said();                               // once: what was learnt
int moved();                                      // lines asked in the list since the last time
int load();                                       // a deck to load + 1, 5: any that is free, 0: none
void close();                                     // before the drivers go: the lights out
// --- the thread that reads the ports
bool take(uint32_t tag, const rack::midi::Message& m);  // true: it was for the decks
}  // namespace dj
