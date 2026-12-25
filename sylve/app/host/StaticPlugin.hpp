#pragma once
#include <jansson.h>
#include <string>
#include <vector>
namespace host {
/// The modules of the last session opened that the application does not have
/// (they are left out; the screen says it once).
void noteMissing(json_t* rootJ);
std::vector<std::string>& missing();
bool ours();  // the patch read last was written by the application, not by VCV Rack
/// The arrangement in the patch (app/engine/Arrangement.cpp). Null = a rack emptied.
void arrangementSave(json_t* rootJ);
void arrangementLoad(json_t* rootJ);
}
