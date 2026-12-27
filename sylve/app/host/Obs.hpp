#pragma once
#include <cstdint>
#include <string>
namespace obs {
/// LUCIOLE's image in OBS, without its window: a page that OBS opens with its source « Browser » (nothing to install),
/// on this computer only (127.0.0.1). The page says its size, each image goes to it whole. Nobody looks: nothing is drawn.
static constexpr int kPort = 47910;
void step(bool open);                  // UI thread, once a frame: opens, closes
void close();
bool wanted(int& w, int& h);           // somebody looks, at this size
void give(const uint8_t* nv12, int w, int h);
std::string address(bool over);        // `over`: black is see-through
std::string state();                   // a few words
}  // namespace obs
