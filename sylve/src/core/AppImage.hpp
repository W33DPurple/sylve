#pragma once
// (app) The image of LUCIOLE on its page (app/ui/Page.cpp). A picture of the page (<image href=...>) named "sylve:live" is the
// one that plays: the machine draws it at the size of its place, the window lays it under the page, which is open there.
// "sylve:scene/3/1" (the scene, its variant) and "sylve:pic/0" (a photo) are the small ones of its lists. A widget inside that
// of the machine gives them (facades/LucioleFacade.hpp): textures of the window's context, the first row at the bottom. UI thread.
#include <cstdint>
#include <string>

namespace appcore {
struct Image {
	virtual ~Image() = default;
	/// The page shows the image, `w` x `h` pixels of the screen. Said again at each frame: no more, and nobody looks.
	virtual void imageWant(int w, int h) = 0;
	/// The texture of the image as it is now, and its size: another program or a second screen may have chosen it. 0: none yet.
	virtual unsigned imageNow(int& w, int& h) = 0;
	/// The texture of the small picture "scene/3/1", "pic/0", and its size. 0: not drawn yet.
	virtual unsigned imageSmall(const std::string& name, int& w, int& h) = 0;
	/// Another number: one of the small pictures is no longer the same.
	virtual uint32_t imageSerial() = 0;
};
}  // namespace appcore
