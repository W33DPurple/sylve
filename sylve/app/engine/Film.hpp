#pragma once
// The images that go with the sound of an export (Export.hpp), written beside it (app/ui/Film.cpp). The sound waits
// for each image: a film is as exact as it is slow. Everything on the thread of the window; "" = done, else why not.
#include <cstdint>
#include <memory>
#include <string>

namespace appeng {

struct Film {
	virtual ~Film() {}
	int w = 1920, h = 1080, fps = 60;
	std::string path;                                      // the film, set by begin()
	virtual std::string begin(const std::string& wav, float rate) = 0;  // the sound goes into this file, being written
	virtual std::string image(int64_t n) = 0;              // the n-th, for the second n / fps
	virtual std::string end() = 0;                         // the sound is whole: the film is closed
	virtual void drop() = 0;                               // nothing is left of it
};

}  // namespace appeng
